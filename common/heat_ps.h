/*
 * Copyright (c) 2025-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef heat_ps_h
#define heat_ps_h

#include "../common/comms.h"

struct heat_ps_workspace {
	struct comms_workspace * comms_ws;
	bool exit;
	bool thread_running;
	bool thread_error;
	float thread_voltage;
	float thread_voltage_sp;
	float thread_current;
	float thread_current_sp;
	float thread_voltage_protection;
	bool thread_state;
	pthread_mutex_t busy;
};


struct heat_ps_workspace * init_heat_ps(const char *, const char *);
void free_heat_ps(struct heat_ps_workspace *);
int launch_get_data_thread_heat_ps(struct heat_ps_workspace *);
int set_voltage_heat_ps(struct heat_ps_workspace *, float);
int set_current_heat_ps(struct heat_ps_workspace *, float);
int set_voltage_protection_heat_ps(struct heat_ps_workspace *, float);
int set_on_heat_ps(struct heat_ps_workspace *);
int set_off_heat_ps(struct heat_ps_workspace *);
int get_voltage_heat_ps(struct heat_ps_workspace *, float *);
int get_voltage_sp_heat_ps(struct heat_ps_workspace *, float *);
int get_current_heat_ps(struct heat_ps_workspace *, float *);
int get_current_sp_heat_ps(struct heat_ps_workspace *, float *);
int get_voltage_protection_heat_ps(struct heat_ps_workspace *, float *);
int get_state_heat_ps(struct heat_ps_workspace *, bool *);

#endif /* heat_ps_h */
