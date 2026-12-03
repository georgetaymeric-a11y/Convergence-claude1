/*
 * Copyright (c) 2026-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef aenavio_h
#define aenavio_h

#include "convergence.h"

struct aebus_workspace;

enum aenavio_sensor_t { aenavio_input,
	                aenavio_output };

enum aenavio_operating_mode {
	aenavio_analog_mode = 0,
	aenavio_automatic_mode = 1,
	aenavio_serial_mode = 2,
	aenavio_unknown_mode = -1
};

struct aenavio_workspace {
	struct aebus_workspace * aebus_ws;
	bool thread_running, exit;
	bool thread_error;
	enum aenavio_operating_mode thread_operating_mode;
	uint8_t thread_motor_mov;
	int16_t thread_bias;
	uint32_t thread_status;
	uint64_t thread_fault_status;
	float thread_r, thread_x, thread_p, thread_q, thread_percentage_load, thread_percentage_tune;
};

struct aenavio_workspace * init_aenavio(const char *, const char *, const int, const uint8_t);
void free_aenavio(struct aenavio_workspace *);
int launch_get_data_thread_aenavio(struct aenavio_workspace *);
int set_tune_aenavio(struct aenavio_workspace *, float);
int set_load_aenavio(struct aenavio_workspace *, float);
int set_operating_mode_aenavio(struct aenavio_workspace *, enum aenavio_operating_mode);
int wait_loadtune_targets_aenavio(struct aenavio_workspace *, float, float, uint32_t);
int get_operating_mode_aenavio(struct aenavio_workspace *, enum aenavio_operating_mode *);
int get_loadtune_aenavio(struct aenavio_workspace *, float *, float *);
int get_dcbias_aenavio(struct aenavio_workspace *, int16_t *);
int get_sensors_readings(struct aenavio_workspace *, float *, float *, float *, float *);
int get_status_aenavio(struct aenavio_workspace *, uint32_t *);
int get_fault_status_aenavio(struct aenavio_workspace *, uint64_t *);
int get_motor_mov_aenavio(struct aenavio_workspace *, uint8_t *);
#endif /* aenavio_h */
