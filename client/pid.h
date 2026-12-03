/*
 * Copyright (c) 2025-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include <stdlib.h>

#include "optris.h"
#include "heat_ps.h"

struct pid_workspace {
	struct heat_ps_workspace * heat_ps_ws;
	struct optris_workspace * optris_ws;
	long cycle_interval;
	float p, i, d;
	float target_temp;
	float ramped_setpoint;
	float ramp;
	float max_output_ramp;
	float max_ramp_delta;
	float max_temp;
	bool thread_running;
	bool exit;
};

struct pid_workspace * init_pid(struct heat_ps_workspace *, struct optris_workspace *, long, float, float, float, float, float, float, float);
void free_pid(struct pid_workspace *);
void set_pid(struct pid_workspace *, float, float, float);
void get_pid(struct pid_workspace *, float *, float *, float *);
void set_target_pid(struct pid_workspace *, float);
void get_target_pid(struct pid_workspace *, float *);
void set_ramp_pid(struct pid_workspace *, float);
void get_ramp_pid(struct pid_workspace *, float *);
void set_max_output_ramp_pid(struct pid_workspace *, float);
void get_max_output_ramp_pid(struct pid_workspace *, float *);
void set_max_ramp_delta_pid(struct pid_workspace *, float);
void get_max_ramp_delta_pid(struct pid_workspace *, float *);
