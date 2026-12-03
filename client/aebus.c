/*
 * Copyright (c) 2026-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include <assert.h>

#include "convergence.h"
#include "aebus.h"

#define AE_BUS_ACK 0x6
#define AE_BUS_NOACK 0x15

struct aebus_workspace * init_aebus(const char * name, const char * ip_address, int port, uint8_t address) {
	struct aebus_workspace * ws;
	int res;

	if (address <= 0 || address > 31) {
		pdebug("aebus: %s: invalid address\n", name);
		return NULL;
	}

	ws = (struct aebus_workspace *) malloc(sizeof(struct aebus_workspace));
	if (ws == NULL) return NULL;
	memset(ws, 0, sizeof(struct aebus_workspace));

	ws->comms_ws = init_comms(name, TCP);
	res = new_comms(ws->comms_ws, ip_address, port);
	if (res < 0) {
		free_aebus(ws);
		return NULL;
	}

	ws->address = address;
	connect_comms(ws->comms_ws);
	return ws;
}

void free_aebus(struct aebus_workspace * ws) {
	if (ws == NULL) return;
	if (ws->comms_ws != NULL) free_comms(ws->comms_ws);
	free(ws);
}

static uint8_t checksum_aebus(const unsigned char * telegram, int length) {
	uint8_t cs = 0;
	// XOR all bytes except the checksum byte (last byte)
	for (int i = 0; i < length; i++) cs ^= telegram[i];
	return cs;
}

static int wait_for_ack(struct aebus_workspace * ws) {
	char ack;
	int res = recv_comms(ws->comms_ws, &ack, 1, 1000000);
	if (res != 1) return -1;
	if (ack != AE_BUS_ACK) {
		printf("invalid ACK\n");
		return -2;
	}
	return 0;
}

static int send_ack(struct aebus_workspace * ws) {
	const char ack = AE_BUS_ACK;
	int res = send_comms(ws->comms_ws, &ack, 1);
	if (res < 0) return -2;
	return 0;
}

static int recv_exact_aebus(struct aebus_workspace * ws, unsigned char * buf, int len, unsigned long timeout) {
	int received = 0;
	while (received < len) {
		int res = recv_comms(ws->comms_ws, (char *) buf + received, len - received, timeout);
		if (res <= 0) return res;
		received += res;
	}
	return received;
}

int query_aebus(struct aebus_workspace * ws, uint8_t cmd_code, const uint8_t * data, const uint8_t data_length,
                unsigned char ** response_buf, int * response_len) {
	if (ws == NULL || ws->comms_ws == NULL) return -1;
	if (data_length < 0 || data_length > 255) return -3;
	if (data_length > 0 && data == NULL) return -4;

	bool has_optional_length = (data_length > 6) ? 1 : 0;
	uint8_t header_data_len_bits = has_optional_length ? 7 : data_length;

	int request_len = 2 + (has_optional_length ? 1 : 0) + data_length + 1;

	unsigned char * telegram = malloc(request_len);
	if (telegram == NULL) return -5;

	telegram[0] = (uint8_t) ((ws->address << 3) | (header_data_len_bits & 0x07));
	telegram[1] = cmd_code;

	int data_pos = has_optional_length ? 3 : 2;
	if (has_optional_length) telegram[2] = data_length;

	if (data_length > 0) memcpy(telegram + data_pos, data, data_length);
	telegram[data_pos + data_length] = checksum_aebus(telegram, data_pos + data_length);

	int res = send_comms(ws->comms_ws, (char *) telegram, request_len);
	free(telegram);
	if (res < 0) return -6;

	// wait for ack
	if (wait_for_ack(ws) < 0) return -7;

	// get answer
	unsigned char * answer = malloc(2);
	assert(answer != NULL);
	res = recv_exact_aebus(ws, answer, 2, 1000000);
	if (res != 2) {
		free(answer);
		return -8;
	}

	// check address in header
	if (((answer[0] >> 3) & 0x1F) != ws->address) {
		free(answer);
		return -9;
	}

	// check cmd_code in header
	if (answer[1] != cmd_code) {
		free(answer);
		return -10;
	}

	char resp_data_len = answer[0] & 0x07;

	int expected_len = 0;
	if (resp_data_len < 7) {
		// expected_len = header + cmd_code + data + checksum
		expected_len = 1 + 1 + resp_data_len + 1;
		answer = realloc(answer, expected_len);
		assert(answer != NULL);
		res = recv_exact_aebus(ws, answer + 2, expected_len - 2, 1000000);
		if (res != expected_len - 2) {
			free(answer);
			return -11;
		}
	} else {
		// read optional length
		answer = realloc(answer, 3);
		assert(answer != NULL);

		res = recv_exact_aebus(ws, answer + 2, 1, 1000000);
		if (res != 1) {
			free(answer);
			return -12;
		}

		expected_len = 3 + answer[2] + 1;

		answer = realloc(answer, expected_len);
		assert(answer != NULL);

		res = recv_exact_aebus(ws, answer + 3, expected_len - 3, 1000000);
		if (res != expected_len - 3) {
			free(answer);
			return -13;
		}
	}
	uint8_t expected_checksum = checksum_aebus(answer, expected_len - 1);
	if (answer[expected_len - 1] != expected_checksum) {
		free(answer);
		return -14;
	}

	// send ack
	res = send_ack(ws);
	if (res < 0) {
		free(answer);
		return -15;
	}

	*response_buf = answer;
	*response_len = expected_len;
	return 0;
}

const char * describe_csr_aebus(uint8_t csr) {
	switch (csr) {
		case 0: return "Command accepted";
		case 4: return "Parameter is out of its acceptable range";
		case 9: return "Data byte count is incorrect";
		case 31: return "Active preset is incorrect";
		case 32: return "Automatic tune mode is active with RF output power on; command is invalid";
		case 33: return "Selected serial digital to analog converter (SDAC) is invalid";
		case 34: return "Selected SADC channel is invalid";
		case 35: return "Serial control mode is inactive";
		case 36: return "Selected potentiometer is invalid";
		case 37: return "Selected preset is invalid";
		case 38: return "Trajectory count is invalid";
		case 39: return "Invalid sensor select parameter was received";
		case 40: return "Invalid control mode parameters were received";
		case 41: return "Serial communication address is invalid";
		case 42: return "Service log sector is invalid";
		case 43: return "Selected host command parameter is out of range";
		case 47: return "Motor movement disabled";
		case 48: return "Motor is already moving";
		case 49: return "An invalid Xilinx data byte count was detected";
		case 50: return "Motor movement failed";
		case 94: return "The unit is in ISP SEEPROM Xilinx configuration data loop";
		default: return "Unknown AE Bus CSR";
	}
}

int command_aebus(struct aebus_workspace * ws, uint8_t cmd_code, const uint8_t * data, const int data_length) {
	unsigned char * response_buf;
	int response_len;

	int res = query_aebus(ws, cmd_code, data, data_length, &response_buf, &response_len);
	if (res < 0) return res;

	// For a command that does not return data, AE Bus returns: header, cmd_code, CSR, checksum
	// so response_len should be 4 and payload length should be 1.
	if (response_len != 4) {
		free(response_buf);
		return -15;
	}

	const uint8_t resp_data_len = response_buf[0] & 0x07;
	if (resp_data_len != 1) {
		free(response_buf);
		return -16;
	}

	unsigned char csr = response_buf[2];
	free(response_buf);

	// CSR 0 means accepted
	return csr;
}
