/*
 * Copyright (c) 2022-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#define _POSIX_C_SOURCE 200809L
#include <string.h>

#include "vat.h"

struct vat_workspace * init_vat(const char * name, const char * ip_address, const int port) {
	struct vat_workspace * ws;
	int res;
	ws = (struct vat_workspace *) malloc(sizeof(struct vat_workspace));
	memset(ws, 0, sizeof(struct vat_workspace));
	ws->comms_ws = init_comms(name, TCP);
	res = new_comms(ws->comms_ws, ip_address, port);
	if (res < 0) {
		free_vat(ws);
		return NULL;
	}
	connect_comms(ws->comms_ws);
	pthread_mutex_init(&ws->busy, NULL);
	return ws;
}

void free_vat(struct vat_workspace * ws) {
	if (ws->thread_running) {
		ws->exit = true;
	} else {
		free_comms(ws->comms_ws);
		free(ws);
	}
	// actual free called by watchdog thread before exiting
}

int8_t build_telegram(char ** telegram, uint8_t address, uint8_t service, uint32_t parameter, uint8_t index, char * value) {
	// telegram is #[address]p:[service][parameter][index][value]\r\n
	// all in hexadecimal, so double the number of bytes (e.g. 255 (1 byte) = ff (2 chars))
	// [value] is only for set command
	uint8_t value_size;
	if (address == 0) return -1;
	if (value != NULL) value_size = strlen(value);
	else value_size = 0;
	if (service == 0x0B && value_size != 0) return -2;
	uint8_t telegram_length = 1+3+2+2+8+2+value_size+2+1;
	*telegram = (char *) malloc(telegram_length);
	memset(*telegram, 0, telegram_length);
	snprintf(*telegram+0,  4+1, "#%03d", address);
	snprintf(*telegram+4,  4+1, "p:%02X", service);
	snprintf(*telegram+8,  8+1, "%08X", parameter);
	snprintf(*telegram+16, 2+1, "%02X", index);
	if (value_size != 0) memcpy(*telegram+18, value, value_size);
	snprintf(*telegram+18+value_size, 2+1, "\r\n");
	return telegram_length-1;
}

int8_t has_error(char * telegram) {
	int res;
	sscanf(telegram+6, "%02x", &res);
	return res;
}

int send_command(struct vat_workspace * ws, char ** telegram, int address, uint8_t service, uint32_t parameter, uint8_t index, char * value) {
	char * telegram_send;
	uint8_t telegram_length;
	int res;

	res = build_telegram(&telegram_send, address, service, parameter, index, value);
	if (res < 0) return -1;
	telegram_length = res;
	pthread_mutex_lock(&ws->busy);
	res = send_comms(ws->comms_ws, telegram_send, telegram_length);
	if (res < 0) {
		pthread_mutex_unlock(&ws->busy);
		return -2;
	}

	*telegram = (char *) malloc(50);
	int retries = 2;
	while (retries >=0) {
		res = recv_until_comms(ws->comms_ws, *telegram, 50, '\n', 100000);
		if (res < 0) {
			pthread_mutex_unlock(&ws->busy);
			free(telegram_send);
			return -3;
		}
		telegram_length = res;
		if (telegram_length < 9) { // error code is on chars 7 and 8
			pthread_mutex_unlock(&ws->busy);
			free(telegram_send);
			return -4;
		}
		if (has_error(*telegram)) {
			pthread_mutex_unlock(&ws->busy);
			free(telegram_send);
			return -5;
		}
		(*telegram)[telegram_length] = 0;
		if (strncmp(telegram_send, *telegram, 6) || strncmp(telegram_send+6, *telegram+8, 12)) {
			pdebug("vat: got wrong answer. retrying...\n");
			retries--;
			continue;
		}
		break;
	}
	pthread_mutex_unlock(&ws->busy);
	free(telegram_send);
	//pdebug("vat: res=%d, answer=%s\n", res, *telegram);
	return telegram_length;
}

int set_command(struct vat_workspace * ws, int address, uint32_t parameter, uint8_t index, char * value) {
	char * telegram = NULL;
	int res;
	res = send_command(ws, &telegram, address, 0x01, parameter, index, value);
	if (res < 0) {
		if (telegram != NULL) free(telegram);
		pdebug("vat: error %02x setting parameter %08X:%02X\n", res, parameter, index);
		return -1;
	}
	free(telegram);
	return 0;
}

int get_command(struct vat_workspace * ws, int address, uint32_t parameter, uint8_t index, char ** value) {
	char * telegram = NULL;
	uint8_t telegram_length;
	int res;
	res = send_command(ws, &telegram, address, 0x0B, parameter, index, NULL);
	if (res < 0) {
		if (telegram != NULL) free(telegram);
		pdebug("vat: error %d (%02x) getting parameter %08X:%02X\n", res, res, parameter, index);
		return -1;
	}
	telegram_length = res;
	if (telegram_length < 23) {
		pdebug("vat: not enough data (%d) in response: %s\n", telegram_length, telegram);
		free(telegram);
		return -2;
	}
	*value = (char *) malloc(telegram_length-20-2+1);
	strncpy(*value, telegram+20, telegram_length-20-2);
	(*value)[telegram_length-20-2] = 0;
	free(telegram);
	return 0;
}

int get_float(struct vat_workspace * ws, int address, uint32_t parameter, uint8_t index, float * value) {
	char * value_s = NULL;
	int res;
	res = get_command(ws, address, parameter, index, &value_s);
	if (res < 0) {
		if (value_s != NULL) free(value_s);
		return -1;
	}
	*value = strtof(value_s, NULL);
	//pdebug("vat: parameter=0x%08x, value_s=%s, float = %e\n", parameter, value_s, *value);
	free(value_s);
	return 0;
}

int set_float(struct vat_workspace * ws, int address, uint32_t parameter, uint8_t index, float value) {
	char value_s[20];
	snprintf(value_s, 20, "%.3e", value);
	return set_command(ws, address, parameter, index, value_s);
}

int get_uint8(struct vat_workspace * ws, int address, uint32_t parameter, uint8_t index, uint8_t * value) {
	char * value_s = NULL;
	int res;
	long value_l;
	res = get_command(ws, address, parameter, index, &value_s);
	if (res < 0) {
		if (value_s != NULL) free(value_s);
		return -1;
	}
	value_l = strtol(value_s, NULL, 10);
	*value = (uint8_t) value_l;
	//pdebug("vat: parameter=0x%08x, value_s=%s, uint8 = %d\n", parameter, value_s, *value);
	free(value_s);
	return 0;
}

int set_uint8(struct vat_workspace * ws, int address, uint32_t parameter, uint8_t index, uint8_t value) {
	char value_s[20];
	snprintf(value_s, 20, "%d", value);
	return set_command(ws, address, parameter, index, value_s);
}

int config_vat(struct vat_workspace * ws, int address, float full_scale_torr) {
	int res;
	// full scale unit to torr
	res = set_uint8(ws, address, 0x12010301, 0x00, 4);
	if (res < 0) return -1;
	// upper limit pressure
	res = set_float(ws, address, 0x12010302, 0x00, full_scale_torr);
	if (res < 0) return -2;
	// lower limit pressure
	res = set_float(ws, address, 0x12010303, 0x00, 0);
	if (res < 0) return -3;
/*
	// power fail option enable
	res = set_uint8(ws, address, 0x22010000, 0x00, 1);
	if (res < 0) return -4;
	// power fail option functionality
	res = set_uint8(ws, address, 0x22030000, 0x00, 1);
	if (res < 0) return -5;
	// power fail option delay
	res = set_float(ws, address, 0x22040000, 0x00, 1.9);
	if (res < 0) return -6;
*/
	// select controller 1
	res = set_uint8(ws, address, 0x07100000, 0x00, 1);
	if (res < 0) return -7;
	// control algorithm
	res = set_uint8(ws, address, 0x07110100, 0x00, 0);
	if (res < 0) return -8;
	// learn data bank
	res = set_uint8(ws, address, 0x07110205, 0x00, 0);
	if (res < 0) return -9;
	// pressure ramp enable
	res = set_uint8(ws, address, 0x07110301, 0x00, 1);
	if (res < 0) return -10;
	// pressure ramp time
	res = set_float(ws, address, 0x07110302, 0x00, 5);
	if (res < 0) return -11;
	// pressure ramp use time
	res = set_uint8(ws, address, 0x07110304, 0x00, 0);
	if (res < 0) return -12;
	// pressure ramp start with actual pressure value
	res = set_uint8(ws, address, 0x07110305, 0x00, 1);
	if (res < 0) return -13;
	return 0;
}

int act_valve_vat(struct vat_workspace * ws, int address, bool open) {
	int res;
	// control mode 4 (open) or 3 (close)
	if (open) res = set_command(ws, address, 0x0F020000, 0x00, "4");
	else res = set_command(ws, address, 0x0F020000, 0x00, "3");
	if (res < 0) return res;
	return 0;
}

static int get_data(struct vat_workspace * ws, int (*retrieve_func)(struct vat_workspace *, int, float*), float ws_value, bool thread_error, int address, float * value) {
	if (ws->thread_running) {
		*value = ws_value;
		if (thread_error) return -1;
		else return 0;
	} else return retrieve_func(ws, address, value);
}

static int retrieve_p(struct vat_workspace * ws, int address, float * value) {
	return get_float(ws, address, 0x07010000, 0x00, value);
}

int get_p_vat(struct vat_workspace * ws, int address, float * value) {
	//pdebug("get_p_vat addr %d\n", address);
	return get_data(ws, &retrieve_p, ws->p, ws->thread_p_error, address, value);
}

static int retrieve_target_p(struct vat_workspace * ws, int address, float * value) {
	return get_float(ws, address, 0x07020000, 0x00, value);
}

int get_target_p_vat(struct vat_workspace * ws, int address, float * value) {
	//pdebug("get_target_p_vat addr %d\n", address);
	return get_data(ws, &retrieve_target_p, ws->target_p, ws->thread_target_p_error, address, value);
}

int set_target_p_vat(struct vat_workspace * ws, int address, float value) {
	int res;
	//pdebug("set_target_p_vat addr %d\n", address);
	res = set_float(ws, address, 0x07020000, 0x00, value);
	if (res < 0) return -1;
	// control mode 5 (pressure control)
	res = set_uint8(ws, address, 0x0F020000, 0x00, 5);
	if (res < 0) return -2;
	return 0;
}

static int retrieve_aperture(struct vat_workspace * ws, int address, float * value) {
	//pdebug("get_aperture_vat addr %d\n", address);
	return get_float(ws, address, 0x11010000, 0x00, value);
}

int get_aperture_vat(struct vat_workspace * ws, int address, float * value) {
	return get_data(ws, &retrieve_aperture, ws->aperture, ws->thread_aperture_error, address, value);
}

static int retrieve_target_aperture(struct vat_workspace * ws, int address, float * value) {
	//pdebug("get_target_aperture_vat addr %d\n", address);
	return get_float(ws, address, 0x11020000, 0x00, value);
}

int get_target_aperture_vat(struct vat_workspace * ws, int address, float * value) {
	return get_data(ws, &retrieve_target_aperture, ws->target_aperture, ws->thread_target_aperture_error, address, value);
}

int set_target_aperture_vat(struct vat_workspace * ws, int address, float value) {
	int res;
	//pdebug("set_target_aperture_vat addr %d\n", address);
	// set target position
	res = set_float(ws, address, 0x11020000, 0x00, value);
	if (res < 0) return -1;
	// control mode 2 (position)
	res = set_uint8(ws, address, 0x0F020000, 0x00, 2);
	if (res < 0) return -2;
	return 0;
}

static int retrieve_status(struct vat_workspace * ws, int address, uint8_t * value) {
	//pdebug("get_target_aperture_vat addr %d\n", address);
	return get_uint8(ws, address, 0x10100000, 0x00, value);
}

int get_status_vat(struct vat_workspace * ws, int address, uint8_t * value) {
	if (ws->thread_running) {
		*value = ws->status;
		if (ws->thread_status_error) return -1;
		else return 0;
	} else return retrieve_status(ws, address, value);
}

int zero_sensor_vat(struct vat_workspace * ws, int address) {
	int res;
	//pdebug("zero_sensor_vat addr %d\n", address);
	// enable zero adjust on sensor 1
	res = set_uint8(ws, address, 0x12010401, 0x00, 1);
	if (res < 0) return -1;
	// execute zero adjust
	res = set_uint8(ws, address, 0x12040400, 0x00, 1);
	if (res < 0) return -2;
	return 0;
}

int learn_vat(struct vat_workspace * ws, int address) {
	int res;
	uint8_t value_uint8;
	float value_f;
	// learn data bank
	res = set_uint8(ws, address, 0x07500200, 0x00, 0);
	if (res < 0) return -1;
	// pressure limit sensor full scale (SFS)
	res = set_float(ws, address, 0x07500300, 0x00, 1);
	if (res < 0) return -2;
	// open speed
	res = set_float(ws, address, 0x07500400, 0x00, 0.5);
	if (res < 0) return -3;
	// start learn
	res = set_uint8(ws, address, 0x07501000, 0x00, 1);
	if (res < 0) return -4;
	while (1) {
		// learn status
		res = get_uint8(ws, address, 0x07500600, 0x00, &value_uint8);
		if (res < 0) return -5;
		pdebug("vat: learn: status ");
		switch (value_uint8) {
		case 0: pdebug_bare("not started\n"); break;
		case 1: pdebug_bare("in progress\n"); break;
		case 2: pdebug_bare("completed successfully\n"); return 0;
		case 3: pdebug_bare("aborted\n"); return -20;
		case 4: pdebug_bare("failed\n"); return -21;
		}
		// learn warnings
		res = get_uint8(ws, address, 0x07500700, 0x00, &value_uint8);
		if (res < 0) return -6;
		if (value_uint8) pdebug("vat: learn: warning ");
		if ((value_uint8>>1) & 1) pdebug_bare("checksum error\n");
		if ((value_uint8>>2) & 1) pdebug_bare("terminated by user\n");
		if ((value_uint8>>3) & 1) pdebug_bare("unsuitable learn condition / pressure too high\n");
		if ((value_uint8>>4) & 1) pdebug_bare("unsuitable learn condition / pressure too low\n");
		if ((value_uint8>>5) & 1) pdebug_bare("pressure decreasing instead of rising\n");
		if ((value_uint8>>6) & 1) pdebug_bare("open pressure does not match\n");
		res = get_p_vat(ws, address, &value_f);
		if (res < 0) return -7;
		pdebug("vat: learn: pressure = %.2e hPa\n", value_f);
		res = get_aperture_vat(ws, address, &value_f);
		if (res < 0) return -8;
		pdebug("vat: learn: aperture = %.1f %%\n", value_f);
		//usleep(200000);
	}
}

static void * get_data_thread(void * workspace) {
	struct vat_workspace * ws = (struct vat_workspace *) workspace;
	int res;
	ws->thread_running = true;
	while (1) {
		if (ws->exit) {
			ws->thread_running = false;
			free_vat(ws);
			return NULL;
		}
		res = retrieve_p(ws, ws->thread_address, &ws->p);
		ws->thread_p_error = res < 0;
		res = retrieve_aperture(ws, ws->thread_address, &ws->aperture);
		ws->thread_aperture_error = res < 0;
		res = retrieve_target_p(ws, ws->thread_address, &ws->target_p);
		ws->thread_target_p_error = res < 0;
		res = retrieve_target_aperture(ws, ws->thread_address, &ws->target_aperture);
		ws->thread_target_aperture_error = res < 0;
		res = retrieve_status(ws, ws->thread_address, &ws->status);
		ws->thread_status_error = res < 0;
		// wait so that requests get a chance of getting the mutex
		nanosleep((const struct timespec[]){{0, 50000000}}, NULL);
	}
}

int launch_get_data_thread_vat(struct vat_workspace * ws, int address) {
	int res;
	pthread_t thread;
	ws->thread_address = address;
	res = pthread_create(&thread, NULL, get_data_thread, (void *) ws);
	if (res < 0) return -1;
	pthread_detach(thread);
	return 0;
}

