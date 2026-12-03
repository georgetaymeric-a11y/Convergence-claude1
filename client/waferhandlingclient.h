/*
 * Copyright (c) 2022-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef WAFERHANDLINGCLIENT_H
#define WAFERHANDLINGCLIENT_H

#include "common/config_parser.h"
#include "client/motor.h"
#include "common/robot.h"
#include "common/waferhandling.h"

struct whclient_workspace {
	struct client_workspace * c_ws;
	struct config_workspace * config;
	struct motor_workspace * lift_ws;
	struct robot_workspace * robot_ws;
	struct motor_workspace * holder_ws;
	bool robot_configured;
	struct robot_stations_workspace * robot_stations;
};

enum place_whclient {holder, lift};

struct whclient_workspace * init_whclient(struct config_workspace *);
bool valid_location_whclient(struct whclient_workspace *, const char *);
int wait_while_busy_whclient(struct whclient_workspace *, uint32_t);

int init_lift_whclient(struct whclient_workspace *);
int home_lift_whclient(struct whclient_workspace *);
int reboot_lift_whclient(struct whclient_workspace *);
int reset_lift_whclient(struct whclient_workspace *);
int factory_reset_lift_whclient(struct whclient_workspace *);
int goto_lift_whclient(struct whclient_workspace *, float);
int move_lift_whclient(struct whclient_workspace *, float);
int slot_move_lift_whclient(struct whclient_workspace *, int);
int wait_while_busy_lift_whclient(struct whclient_workspace *, uint32_t);
int get_position_lift_whclient(struct whclient_workspace *, double *);
int get_velocity_lift_whclient(struct whclient_workspace *, float *);

int init_robot_whclient(struct whclient_workspace *);
int config_robot_whclient(struct whclient_workspace *);
int reset_robot_whclient(struct whclient_workspace *);
int move_r_robot_whclient(struct whclient_workspace *, float);
int move_theta_robot_whclient(struct whclient_workspace *, float);
int move_z_robot_whclient(struct whclient_workspace *, float);
int load_station_robot_whclient(struct whclient_workspace *, int, float *, float *, float *, float *);
int define_station_robot_whclient(struct whclient_workspace *, int, float, float, float, float);
int get_station_number_robot_whclient(struct whclient_workspace *, const char *);
int put_station_robot_whclient(struct whclient_workspace *, int);
int get_station_robot_whclient(struct whclient_workspace *, int);
int get_position_robot_whclient(struct whclient_workspace *, float *, float *, float *, bool *);
int wait_while_busy_robot_whclient(struct whclient_workspace *, uint32_t);

int init_holder_whclient(struct whclient_workspace *);
int prepare_home_holder_whclient(struct whclient_workspace *);
int home_holder_whclient(struct whclient_workspace *);
int reboot_holder_whclient(struct whclient_workspace *);
int reset_holder_whclient(struct whclient_workspace *);
int loading_position_holder_whclient(struct whclient_workspace *);
int move_theta_holder_whclient(struct whclient_workspace *, float);
int move_theta_loading_holder_whclient(struct whclient_workspace *, float);
int move_omega_holder_whclient(struct whclient_workspace *, float);
int stop_omega_holder_whclient(struct whclient_workspace *, bool);
int wait_while_busy_holder_whclient(struct whclient_workspace *, uint32_t);
int get_position_holder_whclient(struct whclient_workspace *, double *);
int get_velocity_holder_whclient(struct whclient_workspace *, float *);

#endif // WAFERHANDLINGCLIENT_H
