/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "convergence.h"
#include "modbus.h"

#define ceil(a,b) (a)/(b) + ((a) % (b) != 0)

struct modbus_workspace * init_modbus(const char * name, enum comms_protocol proto) {
	struct modbus_workspace * ws = (struct modbus_workspace *) malloc(sizeof(struct modbus_workspace));
	memset(ws, 0, sizeof(struct modbus_workspace));
	ws->comms_ws = init_comms(name, proto);
	pthread_mutex_init(&ws->busy, NULL);
	return ws;
}

void free_modbus(struct modbus_workspace * ws) {
	free_comms(ws->comms_ws);
	free(ws);
}

int new_modbus(struct modbus_workspace * ws, const char * ip_address) {
	return new_comms(ws->comms_ws, ip_address, MODBUS_TCP_DEFAULT_PORT);
}

int connect_modbus(struct modbus_workspace * ws) {
	return connect_comms(ws->comms_ws);
}

void set_word(uint8_t * dst, int i, uint16_t word) {
	*(dst+i) = word >> 8;
	*(dst+i+1) = word & 0xff;
}

int header(struct modbus_workspace * ws, uint8_t ** req, uint16_t packet_len) {
	if (packet_len<7) return -10;
	*req = (uint8_t *) malloc(packet_len * sizeof(uint8_t));

	ws->t_id++;

	//pdebug("modbus: request_modbus %d\n", ws->t_id);

	// Transaction id
	set_word(*req, 0, ws->t_id);

	// Modbus protocol
	set_word(*req, 2, 0);

	// Length (length start counting on slave address, so remove the first 6 bytes)
	set_word(*req, 4, packet_len-6);

	// Slave address
	(*req)[6] = MODBUS_TCP_SLAVE;
	
	return 0;
}

int request_modbus(struct modbus_workspace * ws, uint8_t function, uint16_t address, uint16_t nb_data, uint16_t * data, uint16_t * t_id) {
	int packet_len;
	uint8_t * req;
	int res;
	int i;
	uint8_t data_bytes;
	int bytes;

	if (ws == NULL) return -1;
	if (function == 0x10 && data == NULL) return -2;

	if (function == 0x10 && data != NULL) data_bytes = 1 + 2*nb_data;
	else if (function == 0x0f && data != NULL) data_bytes = 1 + ceil(nb_data, 8);
	else data_bytes = 0;
	packet_len = 12 + data_bytes;

	res = header(ws, &req, packet_len);
	if (res < 0) return res;

	// Function
	req[7] = function;

	// Address
	set_word(req, 8, address);

	// Data (single) or nb of data (multi)
	if (function == 0x05 || function == 0x06) set_word(req, 10, data[0]);
	else set_word(req, 10, nb_data);

	// Data (multi)
	if (function == 0x0f || function == 0x10) {
		req[12] = data_bytes - 1; // remove 1 because byte 12 was counted before
		for (i=0; i<nb_data; i++) {
			if (function == 0x10) set_word(req, 13+2*i, data[i]);
			// TODO finish implementation function 15
			// if (function == 15) set_bit(req, 13+...)
		}
	}

	bytes = send_comms(ws->comms_ws, (char *) req, packet_len);
	free(req);
	if (bytes < 0) {
		pdebug("modbus %s: error sending data\n", ws->comms_ws->name);
		pdebug("modbus %s: error code: %d\n", ws->comms_ws->name, bytes);
		return -20;
	}
	if (bytes!=packet_len) {
		pdebug("modbus %s: asked to send %lu bytes, %d bytes were actually sent. retrying...\n", ws->comms_ws->name, packet_len, bytes);
		return request_modbus(ws, function, address, nb_data, data, t_id);
	}

	*t_id = ws->t_id;
	return 0;
}

int request_canopen_modbus(struct modbus_workspace * ws, bool write, uint16_t index, uint8_t subindex, uint16_t nb_data, uint8_t * data, uint16_t * t_id) {
	const int packet_len = 19 + nb_data;
	uint8_t * req;
	int bytes;
	int i;
	int res;

	res = header(ws, &req, packet_len);
	if (res < 0) return res;

	// Function
	req[7] = 0x2B;

	// MEI type = 0x0D CANopen General Reference Request and Response PDU
	req[8] = 0x0D;

	// Protocol options
	set_word(req, 9, 0x0000 | ((write?1:0)<<8));

	// Node ID
	req[11] = 1;

	// Index
	set_word(req, 12, index);

	// Sub-index
	req[14] = subindex;

	// Address
	set_word(req, 15, 0x0000);

	// Amount of data requested
	set_word(req, 17, nb_data);

	for (i=0; i<nb_data; i++) {
		req[19+i] = write ? data[i] : 0;
	}

	bytes = send_comms(ws->comms_ws, (char *) req, packet_len);
	free(req);
	if (bytes < 0) {
		pdebug("modbus %s: error sending data\n", ws->comms_ws->name);
		pdebug("modbus %s: error code: %d\n", ws->comms_ws->name, bytes);
		return -20;
	}
	if (bytes!=packet_len) {
		pdebug("modbus %s: asked to send %lu bytes, %d bytes were actually sent...\n", ws->comms_ws->name, packet_len, bytes);
		return -1;
	}
	*t_id = ws->t_id;
	return 0;
}

int recv_response(struct modbus_workspace * ws, uint16_t t_id, uint8_t ** buf, int timeout) {
	int bytes;
	uint16_t rcvd_t_id;
	*buf = (uint8_t *) malloc(MAX_UDP_SIZE);
	//memset(*buf, 0, MAX_UDP_SIZE);
	// init rcvd_t_id to something different than t_id
	rcvd_t_id = t_id+1;
	while (rcvd_t_id != t_id) {
		bytes = recv_comms(ws->comms_ws, (char *) *buf, MAX_UDP_SIZE, timeout);
		if (bytes == -1) return -30; // used on get_modbus and get_canopen_modbus
		if (bytes <= 0) {
			pdebug("modbus %s: error receiving modbus response: %d\n", ws->comms_ws->name, bytes);
			return -31;
		}
		rcvd_t_id = ((*buf)[0]<<8) + (*buf)[1];
		if (rcvd_t_id != t_id) {
			pdebug("modbus %s: warning: received t_id %d, expected %d\n", ws->comms_ws->name, rcvd_t_id, t_id);
			continue;
		}
	}
	//pdebug("modbus %s: got t_id=%d as expected\n", ws->comms_ws->name, rcvd_t_id);
	// Exception detection
	if ((*buf)[7]&0x80) return -32;
	return bytes;
}

int get_modbus(struct modbus_workspace * ws, uint16_t * data, uint16_t t_id, int timeout) {
	uint8_t * buf;
	int res;
	int i;
	uint8_t nb_words;

	if (ws == NULL) return -41;

	//pdebug("modbus %s: get_modbus %d\n", ws->comms_ws->name, t_id);

	res = recv_response(ws, t_id, &buf, timeout);
	if (res < 0) {
		free(buf);
		if (res == -30) {
			pdebug("modbus %s: get_modbus: no data from recv_response\n", ws->comms_ws->name);
			return -42; //used on read_modbus and write_modbus
		}
		return res;
	}

	// In response to write (function > 4), exit
	if (buf[7] > 4) {
		free(buf);
		return 0;
	}

	// Check message size
	if (9 + buf[8] > res) {
		free(buf);
		return -43;
	}

	// Calculate nb words
	nb_words = ceil(buf[8], 2);

	if (data == NULL) {
		free(buf);
		return -44;
	}
	// Extract data
	for (i=0; i<nb_words; i++) {
		data[i] = (buf[9+2*i]<<8) + buf[9+2*i+1];
		//printf("%04x ", data[i]);
	}
	//printf("\n");

	free(buf);
	return nb_words;
}

int get_canopen_modbus(struct modbus_workspace * ws, uint32_t * data, uint16_t t_id, int timeout) {
	uint8_t * buf;
	int i;
	int res;
	uint8_t nb_bytes;

	if (ws == NULL) return -41;

	res = recv_response(ws, t_id, &buf, timeout);
	if (res < 0) {
		free(buf);
		if (res == -30) {
			pdebug("modbus %s: get_canopen_modbus: no data from recv_response\n", ws->comms_ws->name);
			return -42;
		}
		return res;
	}
	// CANopen response?
	if (buf[7]!=0x2b || buf[8]!=0x0d || res < 19 || res!=19+buf[18]) {
		free(buf);
		return -43;
	}
	if (buf[18] > 4) {
		free(buf);
		return -44;
	}
	for (i=0; i<buf[18]; i++) ((uint8_t *) data)[i] = buf[19+i];
	nb_bytes = buf[18];
	free(buf);
	return nb_bytes;
}

int read_modbus(struct modbus_workspace * ws, uint8_t function, uint16_t address, uint16_t nb_words, uint16_t * data, int timeout) {
	uint16_t t_id;
	int res;
	pthread_mutex_lock(&ws->busy);
	res = request_modbus(ws, function, address, nb_words, NULL, &t_id);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		pdebug("modbus: read_modbus: error requesting to read data: %d\n", res);
		return -1;
	}
	res = get_modbus(ws, data, t_id, timeout);
	pthread_mutex_unlock(&ws->busy);
	if (res == -42) {
		pdebug("modbus %s: read_modbus retrying...\n", ws->comms_ws->name);
		res = connect_modbus(ws);
		if (res < 0) {
			pdebug("modbus %s: read_modbus: error reconnecting\n", ws->comms_ws->name);
			return -10;
		}
		res = read_modbus(ws, function, address, nb_words, data, timeout);
	}
	if (res < 0) {
		pdebug("modbus %s: read_modbus: error getting modbus response: %d\n", ws->comms_ws->name, res);
		return -2;
	}
	return res;
}

int write_modbus(struct modbus_workspace * ws, uint8_t function, uint16_t address, uint16_t nb_words, uint16_t * data, int timeout) {
	uint16_t t_id;
	int res;
	pthread_mutex_lock(&ws->busy);
	res = request_modbus(ws, function, address, nb_words, data, &t_id);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		pdebug("modbus: read_modbus: error requesting to write data: %d\n", res);
		return res;
	}
	res = get_modbus(ws, NULL, t_id, timeout);
	pthread_mutex_unlock(&ws->busy);
	if (res == -42) {
		pdebug("modbus %s: write_modbus retrying...\n", ws->comms_ws->name);
		res = connect_modbus(ws);
		if (res < 0) {
			pdebug("modbus %s: write_modbus: error reconnecting\n", ws->comms_ws->name);
			return -10;
		}
		res = write_modbus(ws, function, address, nb_words, data, timeout);
	}
	if (res < 0) {
		pdebug("modbus %s: write_modbus: error getting modbus response: %d\n", ws->comms_ws->name, res);
		return -2;
	}
	return res;
}

int read_bits_0x01_modbus(struct modbus_workspace * ws, uint16_t address, uint16_t nb_words, uint16_t * data, int timeout) {
	return read_modbus(ws, 0x01, address, nb_words, data, timeout);
}

int read_input_bits_0x02_modbus(struct modbus_workspace * ws, uint16_t address, uint16_t nb_words, uint16_t * data, int timeout) {
	return read_modbus(ws, 0x02, address, nb_words, data, timeout);
}

int read_registers_0x03_modbus(struct modbus_workspace * ws, uint16_t address, uint16_t nb_words, uint16_t * data, int timeout) {
	return read_modbus(ws, 0x03, address, nb_words, data, timeout);
}

int read_input_registers_0x04_modbus(struct modbus_workspace * ws, uint16_t address, uint16_t nb_words, uint16_t * data, int timeout) {
	return read_modbus(ws, 0x04, address, nb_words, data, timeout);
}

int write_bit_0x05_modbus(struct modbus_workspace * ws, uint16_t address, uint16_t nb_words, uint16_t * data, int timeout) {
	return write_modbus(ws, 0x05, address, nb_words, data, timeout);
}

int write_register_0x06_modbus(struct modbus_workspace * ws, uint16_t address, uint16_t * data, int timeout) {
	return write_modbus(ws, 0x06, address, 1, data, timeout);
}

int write_registers_0x10_modbus(struct modbus_workspace * ws, uint16_t address, uint16_t nb_words, uint16_t * data, int timeout) {
	return write_modbus(ws, 0x10, address, nb_words, data, timeout);
}
