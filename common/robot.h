/*
 * Copyright (c) 2021-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef robot_h
#define robot_h

#define _POSIX_C_SOURCE 200809L

#include <stdint.h>
#include <string.h>
#include "modbus.h"

enum axis_robot {r, theta, z};

struct robot_workspace {
	struct comms_workspace * comms_ws;
	bool configured;
	pthread_mutex_t busy_mutex;
	float r, theta, z;
	bool moving;
	bool thread_running, thread_error;
};

struct robot_workspace * init_robot(const char *, const char *);
void free_robot(struct robot_workspace *);
int config_robot(struct robot_workspace *);
int reset_robot(struct robot_workspace *);
int get_position_robot(struct robot_workspace *, float *, float *, float *, bool *);
int launch_status_thread_robot(struct robot_workspace *);
int move_r_robot(struct robot_workspace *, float);
int move_theta_robot(struct robot_workspace *, float);
int move_z_robot(struct robot_workspace *, float);
int load_station_robot(struct robot_workspace *, int, float *, float *, float *, float *);
int define_station_robot(struct robot_workspace *, int, float, float, float, float);
int get_object_robot(struct robot_workspace *, int);
int put_object_robot(struct robot_workspace *, int);
int wait_while_busy_robot(struct robot_workspace *, uint64_t);
#endif /* robot_h */
