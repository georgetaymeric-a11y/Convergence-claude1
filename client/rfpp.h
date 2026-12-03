/*
 * Copyright (c) 2026-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef rfpp_h
#define rfpp_h

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "common/comms.h"

enum rfpp_operating_mode {
	rfpp_panel_mode = 0,
	rfpp_analog_mode = 1,
	rfpp_serial_mode = 2,
	rfpp_unknown_operating_mode = -1
};

enum rfpp_control_mode {
	rfpp_dcv_control = 0,
	rfpp_rfv_control = 1,
	rfpp_aux_control = 2,
	rfpp_power_control = 3,
	rfpp_unknown_control_mode = -1
};

enum rfpp_setpoint_source {
	rfpp_panel_setpoint = 0,
	rfpp_analog_setpoint = 1,
	rfpp_serial_setpoint = 2,
	rfpp_unknown_setpoint_source = -1
};

struct rfpp_status {
	char raw_status[8];
	enum rfpp_operating_mode operating_mode;
	enum rfpp_control_mode control_mode;
	enum rfpp_setpoint_source setpoint_source;
	bool rf_on;
	bool reflected_power_limit;
	bool max_power_limit;
	bool pa_current_limit;
	bool rfok_ready;
	bool overdissipation;
	bool external_cex;
	bool pulsing;
	bool fan_fault;
	bool cover_interlock;
	bool external_interlock;
	bool over_temperature;
	bool rf_output_present;
	bool high_line;
	bool low_line;
	bool available;
	int setpoint_watts;
	int forward_power_watts;
	int reflected_power_watts;
	int max_power_watts;
};

struct rfpp_workspace {
	struct comms_workspace * comms_ws;
	pthread_mutex_t busy;
	bool thread_running, exit;
	bool thread_error;
	bool thread_version_valid;
	int thread_run_preset;
	bool thread_rfok_enabled;
	char thread_version[128];
	struct rfpp_status thread_status;
};

// This client targets the RFPP computer-mode serial protocol over a TCP serial bridge in single-drop mode.
// Write commands additionally require SERIAL CONTROL to be active and REMOTE* asserted on the supply.
struct rfpp_workspace * init_rfpp(const char *, const char *, int);
void free_rfpp(struct rfpp_workspace *);
int launch_get_data_thread_rfpp(struct rfpp_workspace *);

int get_status_rfpp(struct rfpp_workspace *, struct rfpp_status *);
int get_forward_power_rfpp(struct rfpp_workspace *, int *);
int get_reflected_power_rfpp(struct rfpp_workspace *, int *);
int get_setpoint_rfpp(struct rfpp_workspace *, int *);
int get_max_power_rfpp(struct rfpp_workspace *, int *);
int get_run_preset_rfpp(struct rfpp_workspace *, int *);
int get_rfok_enabled_rfpp(struct rfpp_workspace *, bool *);
int get_version_rfpp(struct rfpp_workspace *, char *, size_t);

int set_power_control_rfpp(struct rfpp_workspace *);
int set_serial_setpoint_rfpp(struct rfpp_workspace *);
int set_max_power_rfpp(struct rfpp_workspace *, int);
int set_power_rfpp(struct rfpp_workspace *, int);
int power_on_rfpp(struct rfpp_workspace *);
int power_off_rfpp(struct rfpp_workspace *);

#endif /* rfpp_h */
