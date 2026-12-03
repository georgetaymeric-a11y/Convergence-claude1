/*
 * Copyright (c) 2022-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "waferhandlingclient.h"

#include "client/motor.h"
#include "common/robot.h"

struct whclient_workspace * init_whclient(struct config_workspace * config) {
	struct whclient_workspace * whclient_ws = (struct whclient_workspace *) malloc(sizeof(struct whclient_workspace));
	memset(whclient_ws, 0, sizeof(struct whclient_workspace));
	whclient_ws->config = config;
	whclient_ws->robot_stations = read_stations_wh(whclient_ws->config);
	return whclient_ws;
}

bool valid_location_whclient(struct whclient_workspace * whclient_ws, const char * location) {
	while (!whclient_ws->robot_ws->configured) init_robot_whclient(whclient_ws);
	return valid_location_wh(whclient_ws->robot_stations, location);
}

int wait_while_busy_whclient(struct whclient_workspace * whclient_ws, uint32_t timeout) {
	int res;
	//TODO: add pointer to bool to signal abort wait
	res = wait_while_busy_holder_whclient(whclient_ws, timeout);
	if (res < 0) return -1;
	res = wait_while_busy_robot_whclient(whclient_ws, timeout);
	if (res < 0) return -2;
	res = wait_while_busy_lift_whclient(whclient_ws, timeout);
	if (res < 0) return -3;
	return 0;
}

static int get_position_motor_whclient(struct motor_workspace * motor_ws, double * position) {
	int res;
	int32_t pos_i;
	res = get_position_motor(motor_ws, &pos_i);
	if (res < 0) return -1;
	*position = pos_i/1000.;
	return 0;
}

int get_velocity_motor_whclient(struct motor_workspace * motor_ws, float * velocity) {
	int res;
	int32_t vel_i;
	res = get_velocity_motor(motor_ws, &vel_i);
	if (res < 0) return -1;
	*velocity = vel_i/1000.;
	return 0;
}


int init_lift_whclient(struct whclient_workspace * whclient_ws) {
	int res;
	if (whclient_ws->lift_ws != NULL) free_motor(whclient_ws->lift_ws);
	whclient_ws->lift_ws = init_motor("lift", get_string_value_config(whclient_ws->config, "lift_ip"));
	if (whclient_ws->lift_ws == NULL) return -1;

	res = config_motor(whclient_ws->lift_ws, um, um_s, get_int_value_config(whclient_ws->config, "lift_rated_current"), get_int_value_config(whclient_ws->config, "lift_max_current"), get_int_value_config(whclient_ws->config, "lift_max_velocity"), false, true, 5, 1, 6000, 1);
	if (res < 0) return -2;
	res = set_accel_motor(whclient_ws->lift_ws, get_int_value_config(whclient_ws->config, "lift_accel"), get_int_value_config(whclient_ws->config, "lift_jerk"));
	if (res < 0) return -3;
	res = config_home_switch_motor(whclient_ws->lift_ws, true, true);
	if (res < 0) return -4;
	res = config_neg_limit_motor(whclient_ws->lift_ws, true, true);
	if (res < 0) return -5;
	res = config_pos_limit_motor(whclient_ws->lift_ws, true, true);
	if (res < 0) return -6;

	// gear ratio and feed need to be redefined for the encoder at "feedback 3", because not recognized by auto-setup
	res = set_feedback_selection_motor(whclient_ws->lift_ws, 3, true, true, true);
	if (res < 0) return -7;
	res = set_encoder_resolution_motor(whclient_ws->lift_ws, 600, 5);
	if (res < 0) return -8;
	res = set_gear_ratio_motor(whclient_ws->lift_ws, 5, 1);
	if (res < 0) return -9;
	res = set_feed_constant_motor(whclient_ws->lift_ws, 6000, 1);
	if (res < 0) return -10;

	res = launch_status_thread_motor(whclient_ws->lift_ws);
	if (res < 0) return -11;

	return 0;
}

int home_lift_whclient(struct whclient_workspace * whclient_ws) {
	return home_motor(whclient_ws->lift_ws, 19, get_int_value_config(whclient_ws->config, "lift_homing_speed1"), get_int_value_config(whclient_ws->config, "lift_homing_speed2"), get_int_value_config(whclient_ws->config, "lift_homing_accel"), 0, 100000000);
}

int reboot_lift_whclient(struct whclient_workspace * whclient_ws) {
	int res;
	res = reboot_motor(whclient_ws->lift_ws);
	if (res < 0) return -1;
	sleep(10);
	return init_lift_whclient(whclient_ws);
}

int reset_lift_whclient(struct whclient_workspace * whclient_ws) {
	return reset_motor(whclient_ws->lift_ws);
}

int factory_reset_lift_whclient(struct whclient_workspace * whclient_ws) {
	int res;
	res = factory_settings_motor(whclient_ws->lift_ws);
	if (res < 0) return -1;
	sleep(2);
	return reboot_lift_whclient(whclient_ws);
}

int goto_lift_whclient(struct whclient_workspace * whclient_ws, float position) {
	return goto_motor(whclient_ws->lift_ws, position*1000, get_int_value_config(whclient_ws->config, "lift_max_velocity"));
}

int move_lift_whclient(struct whclient_workspace * whclient_ws, float position) {
	return move_motor(whclient_ws->lift_ws, position*1000, get_int_value_config(whclient_ws->config, "lift_max_velocity"));
}

int slot_move_lift_whclient(struct whclient_workspace * whclient_ws, int slot) {
	float z0 = get_float_value_config(whclient_ws->config, "lift_default_z0");
	float dz = get_float_value_config(whclient_ws->config, "lift_default_dz");
	return goto_lift_whclient(whclient_ws, -(z0 + dz*(slot-1)));
}

int wait_while_busy_lift_whclient(struct whclient_workspace * whclient_ws, uint32_t timeout) {
	return wait_target_reached_motor(whclient_ws->lift_ws, timeout);
}

int get_position_lift_whclient(struct whclient_workspace * whclient_ws, double * position) {
	return get_position_motor_whclient(whclient_ws->lift_ws, position);
}

int get_velocity_lift_whclient(struct whclient_workspace * whclient_ws, float * velocity) {
	return get_velocity_motor_whclient(whclient_ws->lift_ws, velocity);
}

int init_robot_whclient(struct whclient_workspace * whclient_ws) {
	int res;
	pdebug("init_robot_whclient\n");
	if (whclient_ws->robot_ws != NULL) free_robot(whclient_ws->robot_ws);
	whclient_ws->robot_ws = init_robot("hine", get_string_value_config(whclient_ws->config, "robot_ip"));
	if (whclient_ws->robot_ws == NULL) return -1;
	whclient_ws->robot_configured = false;
	res = config_robot_whclient(whclient_ws);
	if (res < 0) return -2;
	return 0;
}

int config_robot_whclient(struct whclient_workspace * whclient_ws) {
	int res;
	res = config_robot(whclient_ws->robot_ws);
	if (res < 0) return -1;
	res = launch_status_thread_robot(whclient_ws->robot_ws);
	if (res < 0) return -2;
	struct robot_stations_workspace * rs = whclient_ws->robot_stations;
	for (int i=0; i<rs->nb_stations; i++) {
		const char * name = rs->stations[i].name;
		float r = rs->stations[i].r;
		float theta = rs->stations[i].theta;
		float z = rs->stations[i].z;
		float drop = rs->stations[i].drop;
		pdebug("waferhandlingclient: define robot station %s %d: r=%.2f, theta=%.2f, z=%.2f, drop=%.2f\n", name, i + 1, r, theta, z, drop);
		res = define_station_robot_whclient(whclient_ws, i + 1, r, theta, z, drop);
		if (res < 0) return -10;
	}
	whclient_ws->robot_configured = true;
	return 0;
}

int reset_robot_whclient(struct whclient_workspace * whclient_ws) {
	pdebug("waferhandlingclient: reset_robot\n");
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return reset_robot(whclient_ws->robot_ws);
}

int move_r_robot_whclient(struct whclient_workspace * whclient_ws, float pos) {
	pdebug("waferhandlingclient: r_move_robot: pos=%.2f\n", pos);
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return move_r_robot(whclient_ws->robot_ws, pos);
}

int move_theta_robot_whclient(struct whclient_workspace * whclient_ws, float pos) {
	pdebug("waferhandlingclient: theta_move_robot: pos=%.2f\n", pos);
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return move_theta_robot(whclient_ws->robot_ws, pos);
}

int move_z_robot_whclient(struct whclient_workspace * whclient_ws, float pos) {
	pdebug("waferhandlingclient: z_move_robot: pos=%.2f\n", pos);
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return move_z_robot(whclient_ws->robot_ws, pos);
}

int load_station_robot_whclient(struct whclient_workspace * whclient_ws, int station, float * r, float * theta, float * z, float * drop) {
	pdebug("waferhandlingclient: load_station_robot: station=%d\n", station);
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return load_station_robot(whclient_ws->robot_ws, station, r, theta, z, drop);
}

int define_station_robot_whclient(struct whclient_workspace * whclient_ws, int station, float r, float theta, float z, float drop) {
	pdebug("waferhandlingclient: define_station_robot: station=%d, r=%.2f, theta=%.2f, z=%.2f\n", station, r, theta, z);
	return define_station_robot(whclient_ws->robot_ws, station, r, theta, z, drop);
}

int get_station_number_robot_whclient(struct whclient_workspace * whclient_ws, const char * station_name) {
	for (int i=0; i<whclient_ws->robot_stations->nb_stations; i++) {
		if (!strcmp(station_name, whclient_ws->robot_stations->stations[i].name)) return i+1;
	}
	return -1;
}

int put_station_robot_whclient(struct whclient_workspace * whclient_ws, int station) {
	pdebug("waferhandlingclient: putStation: station=%d\n", station);
	if (station == 0) return 0; // station 0 is virtual, designating the robot itself
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return put_object_robot(whclient_ws->robot_ws, station);
}

int get_station_robot_whclient(struct whclient_workspace * whclient_ws, int station) {
	pdebug("waferhandlingclient: get_station_robot: station=%d\n", station);
	if (station == 0) return 0; // station 0 is virtual, designating the robot itself
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return get_object_robot(whclient_ws->robot_ws, station);
}

int get_position_robot_whclient(struct whclient_workspace * whclient_ws, float * r, float * theta, float * z, bool * moving) {
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return get_position_robot(whclient_ws->robot_ws, r, theta, z, moving);
}

int wait_while_busy_robot_whclient(struct whclient_workspace * whclient_ws, uint32_t timeout) {
	if (!whclient_ws->robot_configured && config_robot_whclient(whclient_ws) < 0) return -1;
	return wait_while_busy_robot(whclient_ws->robot_ws, timeout);
}


int init_holder_whclient(struct whclient_workspace * whclient_ws) {
	int res;
	if (whclient_ws->holder_ws != NULL) free_motor(whclient_ws->holder_ws);
	whclient_ws->holder_ws = init_motor("holder", get_string_value_config(whclient_ws->config, "holder_ip"));
	if (whclient_ws->holder_ws == NULL) return -1;

	res = config_motor(whclient_ws->holder_ws, mdeg, mHz, get_int_value_config(whclient_ws->config, "holder_rated_current"), get_int_value_config(whclient_ws->config, "holder_max_current"), get_int_value_config(whclient_ws->config, "holder_max_velocity"), true, false, 5*213, 87, 1, 1);
	if (res < 0) return -2;
	res = set_accel_motor(whclient_ws->holder_ws, get_int_value_config(whclient_ws->config, "holder_accel"), get_int_value_config(whclient_ws->config, "holder_jerk"));
	if (res < 0) return -3;
	res = config_home_switch_motor(whclient_ws->holder_ws, false, true);
	if (res < 0) return -4;

	res = launch_status_thread_motor(whclient_ws->holder_ws);
	if (res < 0) return -5;

	return 0;
}

int prepare_home_holder_whclient(struct whclient_workspace * whclient_ws) {
	// get close to home because there are multiple home
	double pos;
	int res = get_position_motor_whclient(whclient_ws->holder_ws, &pos);
	if (res < 0) return -1;
	const double home_period = 10440; // = 360 * 87 / gcd(87,213)
	double new_pos = round(pos/home_period)*home_period + 10;
	pdebug("prepare home holder: now at %.2f, moving to %.2f...\n", pos, new_pos);
	res = move_theta_holder_whclient(whclient_ws, new_pos);
	if (res < 0) return -2;
	return 0;
}

int home_holder_whclient(struct whclient_workspace * whclient_ws) {
	return home_motor(whclient_ws->holder_ws, 19, 200, 50, 100, 0, 100000000);
}

//TODO:
// add auto-setup for Lift and Holder

int reboot_holder_whclient(struct whclient_workspace * whclient_ws) {
	int res;
	res = reboot_motor(whclient_ws->holder_ws);
	if (res < 0) return -1;
	sleep(10);
	return init_holder_whclient(whclient_ws);
}

int reset_holder_whclient(struct whclient_workspace * whclient_ws) {
	int res;
	res = factory_settings_motor(whclient_ws->holder_ws);
	if (res < 0) return -1;
	sleep(2);
	return reboot_holder_whclient(whclient_ws);
}

int loading_position_holder_whclient(struct whclient_workspace * whclient_ws) {
	return move_theta_loading_holder_whclient(whclient_ws, 0);
}

int move_theta_holder_whclient(struct whclient_workspace * whclient_ws, float pos) {
	return goto_motor(whclient_ws->holder_ws, pos*1000, 500);
}

int move_theta_loading_holder_whclient(struct whclient_workspace * whclient_ws, float offset) {
	int res;

	res = prepare_home_holder_whclient(whclient_ws);
	if (res < 0) return -1;

	res = wait_while_busy_holder_whclient(whclient_ws, 60000000);
	if (res < 0) return -2;

	res = home_holder_whclient(whclient_ws);
	if (res < 0) return -3;

	res = move_theta_holder_whclient(whclient_ws, offset + get_float_value_config(whclient_ws->config, "holder_loading_theta"));
	if (res < 0) return -4;

	return 0;
}

int move_omega_holder_whclient(struct whclient_workspace * whclient_ws, float velocity) {
	return set_velocity_motor(whclient_ws->holder_ws, velocity*1000);
}

int stop_omega_holder_whclient(struct whclient_workspace * whclient_ws, bool await_stop) {
	return stop_motor(whclient_ws->holder_ws, await_stop, 60000000);
}

int wait_while_busy_holder_whclient(struct whclient_workspace * whclient_ws, uint32_t timeout) {
	return wait_target_reached_motor(whclient_ws->holder_ws, timeout);
}

int get_position_holder_whclient(struct whclient_workspace * whclient_ws, double * position) {
	return get_position_motor_whclient(whclient_ws->holder_ws, position);
}

int get_velocity_holder_whclient(struct whclient_workspace * whclient_ws, float * velocity) {
	return get_velocity_motor_whclient(whclient_ws->holder_ws, velocity);
}
