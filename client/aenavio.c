/*
 * Copyright (c) 2026-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "aenavio.h"
#include "aebus.h"

struct aenavio_workspace * init_aenavio(const char * name, const char * ip_address, const int port, const uint8_t address) {
	struct aenavio_workspace * ws;

	ws = (struct aenavio_workspace *) malloc(sizeof(struct aenavio_workspace));
	if (ws == NULL) return NULL;
	memset(ws, 0, sizeof(struct aenavio_workspace));
	ws->thread_operating_mode = aenavio_unknown_mode;

	ws->aebus_ws = init_aebus(name, ip_address, port, address);
	if (ws->aebus_ws == NULL) {
		free_aenavio(ws);
		return NULL;
	}

	return ws;
}

void free_aenavio(struct aenavio_workspace * ws) {
	if (ws == NULL) return;
	if (ws->thread_running) {
		ws->exit = true;
	} else {
		free_aebus(ws->aebus_ws);
		free(ws);
	}
	// actual free called by watchdog thread before exiting
}

static int set_16b(struct aenavio_workspace * ws, uint8_t cmd_code, uint16_t value) {
	int res = command_aebus(ws->aebus_ws, cmd_code, (uint8_t *) &value, 2);
	if (res != 0) {
		if (res > 0) {
			pdebug("aenavio: command %u rejected with CSR=%d (%s)\n", cmd_code, res, describe_csr_aebus((uint8_t) res));
		} else {
			pdebug("aenavio: transport error while setting %u value with %u command (%d)\n", value, cmd_code, res);
		}
		return -1;
	}
	return 0;
}

static int retrieve_operating_mode(struct aenavio_workspace * ws, enum aenavio_operating_mode * mode) {
	if (mode == NULL) return -1;
	*mode = aenavio_unknown_mode;
	unsigned char * buf = NULL;
	int buf_len = 0;
	int res = query_aebus(ws->aebus_ws, 163, NULL, 0, &buf, &buf_len);
	if (res != 0) {
		pdebug("aenavio: error getting operating mode (%d)\n", res);
		free(buf);
		return -2;
	}
	uint8_t data_len = buf[0] & 0x07;
	if (data_len != 1) {
		pdebug("aenavio: invalid response while getting operating mode\n");
		free(buf);
		return -3;
	}

	switch (buf[2]) {
	case aenavio_analog_mode:
	case aenavio_automatic_mode:
	case aenavio_serial_mode:
		*mode = (enum aenavio_operating_mode) buf[2];
		break;
	default:
		break;
	}

	free(buf);
	return 0;
}

int set_operating_mode_aenavio(struct aenavio_workspace * ws, enum aenavio_operating_mode mode) {
	uint8_t raw_mode = (uint8_t) mode;

	if (mode != aenavio_analog_mode && mode != aenavio_automatic_mode && mode != aenavio_serial_mode) {
		pdebug("aenavio: invalid operating mode request (%d)\n", mode);
		return -1;
	}

	int res = command_aebus(ws->aebus_ws, 93, &raw_mode, 1);
	if (res != 0) {
		if (res > 0) {
			pdebug("aenavio: failed to set operating mode to %u, CSR=%d (%s)\n", raw_mode, res, describe_csr_aebus((uint8_t) res));
		} else {
			pdebug("aenavio: transport error while setting operating mode to %u (%d)\n", raw_mode, res);
		}
		return -1;
	}

	return 0;
}

int set_tune_aenavio(struct aenavio_workspace * ws, float percentage) {
	if (set_16b(ws, 122, roundf(percentage * 100)) < 0) {
		pdebug("aenavio: error setting tune to %.2f\n", percentage);
		return -1;
	}
	return 0;
}

int set_load_aenavio(struct aenavio_workspace * ws, float percentage) {
	if (set_16b(ws, 112, roundf(percentage * 100)) < 0) {
		pdebug("aenavio: error setting load to %.2f\n", percentage);
		return -1;
	}
	return 0;
}

static int percentage_to_hundredths(float percentage, uint16_t * hundredths) {
	if (hundredths == NULL) return -1;
	if (percentage < 0 || percentage > 100) return -1;
	*hundredths = (uint16_t) roundf(percentage * 100);
	return 0;
}

static bool loadtune_targets_reached(uint16_t load_hundredths, uint16_t tune_hundredths,
                                     uint16_t target_load_hundredths, uint16_t target_tune_hundredths,
                                     uint16_t tolerance_hundredths) {
	return abs((int) load_hundredths - (int) target_load_hundredths) <= tolerance_hundredths &&
	       abs((int) tune_hundredths - (int) target_tune_hundredths) <= tolerance_hundredths;
}

static int retrieve_loadtune_hundredths(struct aenavio_workspace * ws, uint16_t * hundredths_load, uint16_t * hundredths_tune) {
	if (hundredths_load == NULL) return -1;
	if (hundredths_tune == NULL) return -1;
	*hundredths_load = 0;
	*hundredths_tune = 0;
	unsigned char * buf = NULL;
	int buf_len = 0;
	int res = query_aebus(ws->aebus_ws, 180, NULL, 0, &buf, &buf_len);
	if (res != 0) {
		pdebug("aenavio: error getting load and tune settings (%d)\n", res);
		free(buf);
		return -2;
	}
	uint8_t data_len = buf[0] & 0x07;
	if (data_len != 4) {
		pdebug("aenavio: invalid response while getting load and tune settings\n");
		free(buf);
		return -3;
	}
	*hundredths_load = *((uint16_t *) &buf[2]);
	*hundredths_tune = *((uint16_t *) &buf[4]);
	free(buf);
	return 0;
}

static int retrieve_loadtune(struct aenavio_workspace * ws, float * percentage_load, float * percentage_tune) {
	if (percentage_load == NULL) return -1;
	if (percentage_tune == NULL) return -1;
	*percentage_load = -1;
	*percentage_tune = -1;
	uint16_t hundredths_load, hundredths_tune;
	int res = retrieve_loadtune_hundredths(ws, &hundredths_load, &hundredths_tune);
	if (res < 0) return res;
	*percentage_load = hundredths_load / 100.0f;
	*percentage_tune = hundredths_tune / 100.0f;
	return 0;
}

static int retrieve_dcbias(struct aenavio_workspace * ws, int16_t * bias) {
	if (bias == NULL) return -1;
	*bias = 0;
	unsigned char * buf = NULL;
	int buf_len = 0;
	int res = query_aebus(ws->aebus_ws, 186, NULL, 0, &buf, &buf_len);
	if (res != 0) {
		pdebug("aenavio: error getting DC bias reading (%d)\n", res);
		free(buf);
		return -2;
	}
	uint8_t data_len = buf[0] & 0x07;
	if (data_len != 4) {
		pdebug("aenavio: invalid response while getting DC bias reading\n");
		free(buf);
		return -3;
	}
	*bias = *((int16_t *) &buf[4]);
	free(buf);
	return 0;
}

static int retrieve_sensors_readings(struct aenavio_workspace * ws, enum aenavio_sensor_t sensor, float * r, float * x, float * p, float * q) {
	if (r == NULL) return -1;
	*r = 0;
	if (x == NULL) return -1;
	*x = 0;
	if (p == NULL) return -1;
	*p = 0;
	if (q == NULL) return -1;
	*q = 0;
	unsigned char * buf = NULL;
	int buf_len = 0;
	uint8_t sensor_and_params = 0;
	if (sensor == aenavio_output) sensor_and_params = 1;
	int res = query_aebus(ws->aebus_ws, 185, &sensor_and_params, 1, &buf, &buf_len);
	if (res != 0) {
		pdebug("aenavio: error getting sensors readings (%d)\n", res);
		free(buf);
		return -2;
	}
	uint8_t data_len = buf[0] & 0x07;
	if (data_len != 7) {
		pdebug("aenavio: invalid header response while getting sensors readings\n");
		free(buf);
		return -3;
	}
	data_len = buf[2];
	if (data_len != 9) {
		pdebug("aenavio: invalid response while getting sensors readings\n");
		free(buf);
		return -4;
	}
	if ((sensor == aenavio_input && buf[3] != 0) || (sensor == aenavio_output && buf[3] != 1)) {
		pdebug("aenavio: invalid sensor response while getting sensors readings\n");
		free(buf);
		return -5;
	}
	int16_t raw_r_i16 = *((int16_t *) &buf[4]);
	int16_t raw_x_i16 = *((int16_t *) &buf[6]);
	int16_t raw_g_i16 = *((int16_t *) &buf[8]);
	int16_t raw_p_i16 = *((int16_t *) &buf[10]);
	*r = (float) raw_r_i16 * 50 / 1024;
	*x = (float) raw_x_i16 * 50 / 1024;
	*p = (float) raw_p_i16;
	*q = (float) raw_g_i16 / 1024 * *p; // gamma = sqrt(raw_g_i16/1024); q = gamma^2 * p
	free(buf);
	return 0;
}

static int retrieve_status(struct aenavio_workspace * ws, uint32_t * status) {
	if (status == NULL) return -1;
	*status = 0;
	unsigned char * buf = NULL;
	int buf_len = 0;
	int res = query_aebus(ws->aebus_ws, 131, NULL, 0, &buf, &buf_len);
	if (res != 0) {
		pdebug("aenavio: error getting status (%d)\n", res);
		free(buf);
		return -2;
	}
	uint8_t data_len = buf[0] & 0x07;
	if (data_len != 4) {
		pdebug("aenavio: invalid response while getting status\n");
		free(buf);
		return -3;
	}
	*status = *((uint32_t *) &buf[2]);
	free(buf);
	return 0;
}

static int retrieve_fault_status(struct aenavio_workspace * ws, uint64_t * status) {
	if (status == NULL) return -1;
	*status = 0;
	unsigned char * buf = NULL;
	int buf_len = 0;
	int res = query_aebus(ws->aebus_ws, 254, NULL, 0, &buf, &buf_len);
	if (res != 0) {
		pdebug("aenavio: error getting fault status (%d)\n", res);
		free(buf);
		return -2;
	}
	uint8_t data_len = buf[0] & 0x07;
	if (data_len != 7) {
		pdebug("aenavio: invalid header response while getting fault status\n");
		free(buf);
		return -3;
	}
	data_len = buf[2];
	if (data_len != 8) {
		pdebug("aenavio: invalid response while getting fault status\n");
		free(buf);
		return -4;
	}
	*status = *((uint64_t *) &buf[3]);
	free(buf);
	return 0;
}

static int retrieve_motor_mov(struct aenavio_workspace * ws, uint8_t * status) {
	if (status == NULL) return -1;
	*status = 0;
	unsigned char * buf = NULL;
	int buf_len = 0;
	int res = query_aebus(ws->aebus_ws, 135, NULL, 0, &buf, &buf_len);
	if (res != 0) {
		pdebug("aenavio: error getting motor movement (%d)\n", res);
		free(buf);
		return -2;
	}
	uint8_t data_len = buf[0] & 0x07;
	if (data_len != 1) {
		pdebug("aenavio: invalid response while getting motor movement\n");
		free(buf);
		return -3;
	}
	*status = buf[2];
	free(buf);
	return 0;
}

int wait_loadtune_targets_aenavio(struct aenavio_workspace * ws, float target_load, float target_tune, uint32_t timeout) {
	const uint32_t granularity = 50000;
	const uint16_t tolerance_hundredths = 5;
	uint16_t target_load_hundredths, target_tune_hundredths;
	enum aenavio_operating_mode mode;
	bool saw_motion = false;
	uint32_t waited = 0;

	if (ws == NULL) return -1;
	if (ws->thread_running) {
		pdebug("aenavio: wait_loadtune_targets requires the data thread to be stopped\n");
		return -2;
	}
	if (percentage_to_hundredths(target_load, &target_load_hundredths) < 0) return -1;
	if (percentage_to_hundredths(target_tune, &target_tune_hundredths) < 0) return -1;

	int res = retrieve_operating_mode(ws, &mode);
	if (res < 0) {
		pdebug("aenavio: failed to get operating mode while waiting for targets\n");
		return -3;
	}
	if (mode != aenavio_serial_mode) {
		pdebug("aenavio: cannot wait for load/tune targets outside serial operating mode (mode=%d)\n", mode);
		return -4;
	}

	pdebug("aenavio: waiting for load %.2f and tune %.2f targets...\n", target_load, target_tune);
	while (1) {
		uint8_t motor_mov;

		res = retrieve_motor_mov(ws, &motor_mov);
		if (res < 0) {
			pdebug("aenavio: failed to get motor movement while waiting for targets\n");
			return -5;
		}
		if (motor_mov != 0) {
			saw_motion = true;
		} else {
			break;
		}

		if (waited >= timeout) break;

		uint32_t sleep_us = timeout - waited;
		if (sleep_us > granularity) sleep_us = granularity;
		nanosleep((const struct timespec[]){{sleep_us / 1000000, (sleep_us % 1000000) * 1000}}, NULL);
		waited += sleep_us;
	}

	uint16_t load_hundredths, tune_hundredths;

	res = retrieve_loadtune_hundredths(ws, &load_hundredths, &tune_hundredths);
	if (res < 0) {
		pdebug("aenavio: failed to get load/tune while waiting for targets\n");
		return -6;
	}
	if (loadtune_targets_reached(load_hundredths, tune_hundredths, target_load_hundredths, target_tune_hundredths, tolerance_hundredths)) {
		return 0;
	}
	if (saw_motion) {
		pdebug("aenavio: motors stopped at load %.2f and tune %.2f before reaching requested targets\n", load_hundredths / 100.0f, tune_hundredths / 100.0f);
		return -7;
	}

	pdebug("aenavio: timeout while waiting for load/tune targets\n");
	return -8;
}

int get_loadtune_aenavio(struct aenavio_workspace * ws, float * percentage_load, float * percentage_tune) {
	if (ws->thread_running) {
		*percentage_load = ws->thread_percentage_load;
		*percentage_tune = ws->thread_percentage_tune;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_loadtune(ws, percentage_load, percentage_tune);
}

int get_operating_mode_aenavio(struct aenavio_workspace * ws, enum aenavio_operating_mode * mode) {
	if (ws->thread_running) {
		*mode = ws->thread_operating_mode;
		if (ws->thread_error) return -1;
		else return 0;
	}
	return retrieve_operating_mode(ws, mode);
}

int get_dcbias_aenavio(struct aenavio_workspace * ws, int16_t * bias) {
	if (ws->thread_running) {
		*bias = ws->thread_bias;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_dcbias(ws, bias);
}

int get_sensors_readings(struct aenavio_workspace * ws, float * r, float * x, float * p, float * q) {
	if (ws->thread_running) {
		*r = ws->thread_r;
		*x = ws->thread_x;
		*p = ws->thread_p;
		*q = ws->thread_q;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_sensors_readings(ws, aenavio_input, r, x, p, q);
}

int get_status_aenavio(struct aenavio_workspace * ws, uint32_t * status) {
	if (ws->thread_running) {
		*status = ws->thread_status;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_status(ws, status);
}

int get_fault_status_aenavio(struct aenavio_workspace * ws, uint64_t * fault_status) {
	if (ws->thread_running) {
		*fault_status = ws->thread_fault_status;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_fault_status(ws, fault_status);
}

int get_motor_mov_aenavio(struct aenavio_workspace * ws, uint8_t * motor_mov) {
	if (ws->thread_running) {
		*motor_mov = ws->thread_motor_mov;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_motor_mov(ws, motor_mov);
}

static void * get_data_thread(void * workspace) {
	struct aenavio_workspace * ws = (struct aenavio_workspace *) workspace;
	ws->thread_running = true;
	while (1) {
		if (ws->exit) {
			ws->thread_running = false;
			free_aenavio(ws);
			return NULL;
		}
		bool new_thread_error = false;
		new_thread_error |= retrieve_loadtune(ws, &ws->thread_percentage_load, &ws->thread_percentage_tune) < 0;
		new_thread_error |= retrieve_operating_mode(ws, &ws->thread_operating_mode) < 0;
		new_thread_error |= retrieve_dcbias(ws, &ws->thread_bias) < 0;
		new_thread_error |= retrieve_sensors_readings(ws, aenavio_input, &ws->thread_r, &ws->thread_x, &ws->thread_p, &ws->thread_q) < 0;
		new_thread_error |= retrieve_status(ws, &ws->thread_status) < 0;
		new_thread_error |= retrieve_fault_status(ws, &ws->thread_fault_status) < 0;
		new_thread_error |= retrieve_motor_mov(ws, &ws->thread_motor_mov) < 0;
		ws->thread_error = new_thread_error;
		nanosleep((const struct timespec[]){{0, 100000}}, NULL);
	}
}

int launch_get_data_thread_aenavio(struct aenavio_workspace * ws) {
	int res;
	pthread_t thread;
	res = pthread_create(&thread, NULL, get_data_thread, (void *) ws);
	if (res < 0) return -1;
	pthread_detach(thread);
	return 0;
}
