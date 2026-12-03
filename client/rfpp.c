/*
 * Copyright (c) 2026-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#define _POSIX_C_SOURCE 200809L

#include <ctype.h>
#include <string.h>
#include <time.h>

#include "rfpp.h"

#define RFPP_TIMEOUT_US 1000000
#define RFPP_LINE_MAX 256

struct rfpp_workspace * init_rfpp(const char * name, const char * ip_address, int port) {
	struct rfpp_workspace * ws;
	int res;

	ws = (struct rfpp_workspace *) malloc(sizeof(struct rfpp_workspace));
	if (ws == NULL) return NULL;
	memset(ws, 0, sizeof(struct rfpp_workspace));

	res = pthread_mutex_init(&ws->busy, NULL);
	if (res != 0) {
		perror("rfpp: pthread_mutex_init");
		free(ws);
		return NULL;
	}

	ws->comms_ws = init_comms(name, TCP);
	if (ws->comms_ws == NULL) {
		pthread_mutex_destroy(&ws->busy);
		free(ws);
		return NULL;
	}

	res = new_comms(ws->comms_ws, ip_address, port);
	if (res < 0) {
		free_rfpp(ws);
		return NULL;
	}

	res = connect_comms(ws->comms_ws);
	if (res < 0) {
		free_rfpp(ws);
		return NULL;
	}

	return ws;
}

void free_rfpp(struct rfpp_workspace * ws) {
	if (ws == NULL) return;
	if (ws->thread_running) {
		ws->exit = true;
	} else {
		if (ws->comms_ws != NULL) free_comms(ws->comms_ws);
		pthread_mutex_destroy(&ws->busy);
		free(ws);
	}
	// actual free called by watchdog thread before exiting
}

static void normalize_response(char * response) {
	size_t len = strlen(response);
	size_t start = 0;
	size_t end = len;

	for (size_t i = 0; i < len; i++) {
		if (response[i] == '_') response[i] = ' ';
	}

	while (response[start] != '\0' && isspace((unsigned char) response[start])) start++;
	while (end > start && isspace((unsigned char) response[end - 1])) end--;

	if (start > 0 || end < len) memmove(response, response + start, end - start);
	response[end - start] = '\0';
}

static int recv_line(struct rfpp_workspace * ws, char * buf, size_t buf_len) {
	size_t len = 0;
	char c;

	if (buf == NULL || buf_len < 2) return -1;

	while (len < buf_len - 1) {
		int res = recv_comms(ws->comms_ws, &c, 1, RFPP_TIMEOUT_US);
		if (res != 1) return -2;

		if (c == '\r') break;
		if (c == '\n' && len == 0) continue;
		if (c == '\n') break;

		buf[len++] = c;
	}

	buf[len] = '\0';
	normalize_response(buf);
	return (int) len;
}

static int exchange(struct rfpp_workspace * ws, const char * command, char * response, size_t response_len) {
	char command_buf[RFPP_LINE_MAX];
	char local_response[RFPP_LINE_MAX];
	int res;

	if (ws == NULL || ws->comms_ws == NULL || command == NULL) return -1;
	if (strlen(command) + 2 > sizeof(command_buf)) return -2;

	pthread_mutex_lock(&ws->busy);

	snprintf(command_buf, sizeof(command_buf), "%s\r", command);
	res = send_comms(ws->comms_ws, command_buf, (int) strlen(command_buf));
	if (res != (int) strlen(command_buf)) {
		pthread_mutex_unlock(&ws->busy);
		return -3;
	}

	res = recv_line(ws, local_response, sizeof(local_response));
	pthread_mutex_unlock(&ws->busy);
	if (res < 0) return -4;

	if (strcmp(local_response, "N") == 0) {
		pdebug("rfpp: command rejected: %s\n", command);
		return -5;
	}

	if (response != NULL && response_len > 0) {
		snprintf(response, response_len, "%s", local_response);
	}

	return 0;
}

static int execute_command(struct rfpp_workspace * ws, const char * command) {
	char response[RFPP_LINE_MAX];
	int res = exchange(ws, command, response, sizeof(response));
	if (res < 0) return res;
	return 0;
}

static int parse_integer(const char * response, int * value) {
	char * endptr;
	long parsed;

	if (response == NULL || value == NULL) return -1;

	parsed = strtol(response, &endptr, 10);
	if (endptr == response) return -2;

	*value = (int) parsed;
	return 0;
}

static int query_integer(struct rfpp_workspace * ws, const char * command, int * value) {
	char response[RFPP_LINE_MAX];
	int res;

	if (value == NULL) return -1;

	res = exchange(ws, command, response, sizeof(response));
	if (res < 0) return -2;

	res = parse_integer(response, value);
	if (res < 0) {
		pdebug("rfpp: invalid integer response for %s: %s\n", command, response);
		return -3;
	}

	return 0;
}

static int parse_status_nibble(char c) {
	if (c < '0' || c > '?') return -1;
	return c - '0';
}

static int parse_status_response(struct rfpp_status * status, const char * response) {
	char encoded[8];
	int mode, control, setpoint_source;
	int bits4, bits5, bits6, bits7;
	int matched;

	if (status == NULL || response == NULL) return -1;

	memset(status, 0, sizeof(struct rfpp_status));

	matched = sscanf(response, "%7s %d %d %d %d", encoded, &status->setpoint_watts, &status->forward_power_watts,
	                 &status->reflected_power_watts, &status->max_power_watts);
	if (matched != 5) return -2;
	if (strlen(encoded) != 7) return -3;

	mode = parse_status_nibble(encoded[0]);
	control = parse_status_nibble(encoded[1]);
	setpoint_source = parse_status_nibble(encoded[2]);
	bits4 = parse_status_nibble(encoded[3]);
	bits5 = parse_status_nibble(encoded[4]);
	bits6 = parse_status_nibble(encoded[5]);
	bits7 = parse_status_nibble(encoded[6]);
	if (mode < 0 || control < 0 || setpoint_source < 0 || bits4 < 0 || bits5 < 0 || bits6 < 0 || bits7 < 0) return -4;

	snprintf(status->raw_status, sizeof(status->raw_status), "%s", encoded);

	status->operating_mode = (mode <= rfpp_serial_mode) ? (enum rfpp_operating_mode) mode : rfpp_unknown_operating_mode;
	status->control_mode = (control <= rfpp_power_control) ? (enum rfpp_control_mode) control : rfpp_unknown_control_mode;
	status->setpoint_source = (setpoint_source <= rfpp_serial_setpoint) ? (enum rfpp_setpoint_source) setpoint_source : rfpp_unknown_setpoint_source;

	status->rf_on = bits4 & 0x8;
	status->reflected_power_limit = bits4 & 0x4;
	status->max_power_limit = bits4 & 0x2;
	status->pa_current_limit = bits4 & 0x1;

	status->rfok_ready = bits5 & 0x8;
	status->overdissipation = bits5 & 0x4;
	status->external_cex = bits5 & 0x2;
	status->pulsing = bits5 & 0x1;

	status->fan_fault = bits6 & 0x8;
	status->cover_interlock = bits6 & 0x4;
	status->external_interlock = bits6 & 0x2;
	status->over_temperature = bits6 & 0x1;

	status->rf_output_present = bits7 & 0x8;
	status->high_line = bits7 & 0x4;
	status->low_line = bits7 & 0x2;
	status->available = bits7 & 0x1;

	return 0;
}

static int retrieve_status(struct rfpp_workspace * ws, struct rfpp_status * status) {
	char response[RFPP_LINE_MAX];
	int res;

	if (status == NULL) return -1;
	memset(status, 0, sizeof(struct rfpp_status));

	res = exchange(ws, "Q", response, sizeof(response));
	if (res < 0) return -2;

	res = parse_status_response(status, response);
	if (res < 0) {
		pdebug("rfpp: invalid status response: %s\n", response);
		return -3;
	}

	return 0;
}

static int retrieve_run_preset(struct rfpp_workspace * ws, int * preset) {
	if (preset == NULL) return -1;
	*preset = -1;
	return query_integer(ws, "RUN?", preset);
}

static int retrieve_rfok_enabled(struct rfpp_workspace * ws, bool * enabled) {
	int value = 0;
	int res;

	if (enabled == NULL) return -1;
	*enabled = false;

	res = query_integer(ws, "RK?", &value);
	if (res < 0) return -2;

	*enabled = value != 0;
	return 0;
}

static int retrieve_version(struct rfpp_workspace * ws, char * version, size_t version_len) {
	char response[RFPP_LINE_MAX];
	int res;

	if (version == NULL || version_len == 0) return -1;
	version[0] = '\0';

	res = exchange(ws, "VERS?", response, sizeof(response));
	if (res < 0) return -2;

	snprintf(version, version_len, "%s", response);
	return 0;
}

int get_status_rfpp(struct rfpp_workspace * ws, struct rfpp_status * status) {
	if (status == NULL) return -1;
	if (ws->thread_running) {
		*status = ws->thread_status;
		return ws->thread_error ? -1 : 0;
	}
	return retrieve_status(ws, status);
}

int get_forward_power_rfpp(struct rfpp_workspace * ws, int * watts) {
	if (watts == NULL) return -1;
	if (ws->thread_running) {
		*watts = ws->thread_status.forward_power_watts;
		return ws->thread_error ? -1 : 0;
	}
	return query_integer(ws, "W?", watts);
}

int get_reflected_power_rfpp(struct rfpp_workspace * ws, int * watts) {
	if (watts == NULL) return -1;
	if (ws->thread_running) {
		*watts = ws->thread_status.reflected_power_watts;
		return ws->thread_error ? -1 : 0;
	}
	return query_integer(ws, "R?", watts);
}

int get_setpoint_rfpp(struct rfpp_workspace * ws, int * watts) {
	if (watts == NULL) return -1;
	if (ws->thread_running) {
		*watts = ws->thread_status.setpoint_watts;
		return ws->thread_error ? -1 : 0;
	}
	return query_integer(ws, "SP?", watts);
}

int get_max_power_rfpp(struct rfpp_workspace * ws, int * watts) {
	if (watts == NULL) return -1;
	if (ws->thread_running) {
		*watts = ws->thread_status.max_power_watts;
		return ws->thread_error ? -1 : 0;
	}
	return query_integer(ws, "M?", watts);
}

int get_run_preset_rfpp(struct rfpp_workspace * ws, int * preset) {
	if (preset == NULL) return -1;
	if (ws->thread_running) {
		*preset = ws->thread_run_preset;
		return ws->thread_error ? -1 : 0;
	}
	return retrieve_run_preset(ws, preset);
}

int get_rfok_enabled_rfpp(struct rfpp_workspace * ws, bool * enabled) {
	if (enabled == NULL) return -1;
	if (ws->thread_running) {
		*enabled = ws->thread_rfok_enabled;
		return ws->thread_error ? -1 : 0;
	}
	return retrieve_rfok_enabled(ws, enabled);
}

int get_version_rfpp(struct rfpp_workspace * ws, char * version, size_t version_len) {
	if (version == NULL || version_len == 0) return -1;
	if (ws->thread_running) {
		snprintf(version, version_len, "%s", ws->thread_version);
		return (ws->thread_error || !ws->thread_version_valid) ? -1 : 0;
	}
	return retrieve_version(ws, version, version_len);
}

int set_power_control_rfpp(struct rfpp_workspace * ws) {
	return execute_command(ws, "IR");
}

int set_serial_setpoint_rfpp(struct rfpp_workspace * ws) {
	return execute_command(ws, "HS");
}

int set_max_power_rfpp(struct rfpp_workspace * ws, int watts) {
	char command[32];

	if (watts < 0) return -1;

	snprintf(command, sizeof(command), "%d M", watts);
	return execute_command(ws, command);
}

int set_power_rfpp(struct rfpp_workspace * ws, int watts) {
	char command[32];

	if (watts < 0) return -1;

	snprintf(command, sizeof(command), "%d_W", watts);
	return execute_command(ws, command);
}

int power_on_rfpp(struct rfpp_workspace * ws) {
	return execute_command(ws, "G");
}

int power_off_rfpp(struct rfpp_workspace * ws) {
	return execute_command(ws, "S");
}

static void * get_data_thread(void * workspace) {
	struct rfpp_workspace * ws = (struct rfpp_workspace *) workspace;
	struct rfpp_status new_status;
	int new_run_preset;
	bool new_rfok_enabled;
	char new_version[sizeof(ws->thread_version)];

	while (1) {
		bool new_thread_error = false;

		if (ws->exit) {
			ws->thread_running = false;
			free_rfpp(ws);
			return NULL;
		}

		new_thread_error |= retrieve_status(ws, &new_status) < 0;
		new_thread_error |= retrieve_run_preset(ws, &new_run_preset) < 0;
		new_thread_error |= retrieve_rfok_enabled(ws, &new_rfok_enabled) < 0;
		new_thread_error |= retrieve_version(ws, new_version, sizeof(new_version)) < 0;

		ws->thread_status = new_status;
		ws->thread_run_preset = new_run_preset;
		ws->thread_rfok_enabled = new_rfok_enabled;
		snprintf(ws->thread_version, sizeof(ws->thread_version), "%s", new_version);
		ws->thread_version_valid = new_version[0] != '\0';
		ws->thread_error = new_thread_error;

		nanosleep((const struct timespec[]){{0, 100000000}}, NULL);
	}
}

int launch_get_data_thread_rfpp(struct rfpp_workspace * ws) {
	pthread_t thread;
	int res;

	if (ws == NULL) return -1;
	if (ws->thread_running) return 0;

	ws->thread_running = true;
	ws->thread_error = true;
	res = pthread_create(&thread, NULL, get_data_thread, (void *) ws);
	if (res != 0) {
		ws->thread_running = false;
		return -1;
	}

	pthread_detach(thread);
	return 0;
}
