/*
 * Copyright (c) 2021-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "robot.h"

static int send_command_robot(struct robot_workspace *, const char *, bool, bool, int);
static int send_query_robot(struct robot_workspace *, const char *, char *, int, bool, int);

struct robot_workspace * init_robot(const char * name, const char * ip_address) {
	struct robot_workspace * ws;
	int res;
	ws = (struct robot_workspace *) malloc(sizeof(struct robot_workspace));
	memset(ws, 0, sizeof(struct robot_workspace));
	ws->comms_ws = init_comms(name, TCP);
	res = new_comms(ws->comms_ws, ip_address, 695);
	if (res < 0) {
		free_robot(ws);
		return NULL;
	}
	connect_comms(ws->comms_ws);
	if (ws->comms_ws->error) {
		pdebug("robot: retrying to connect...\n");
		nanosleep((const struct timespec[]){{0, 50000000}}, NULL);
		connect_comms(ws->comms_ws);
	}
	pthread_mutex_init(&ws->busy_mutex, NULL);
	return ws;
}

void free_robot(struct robot_workspace * ws) {
	free_comms(ws->comms_ws);
	free(ws);
}

int config_robot(struct robot_workspace * ws) {
	int res;
	// set configured to true in order to be able to send commands
	ws->configured = true;
	res = send_command_robot(ws, "IF1 0\r\n", false, true, 100000);
	if (res < 0) {
		ws->configured = false;
		return -1;
	}
	res = send_command_robot(ws, "SV1 R S 1000000 10 1000 0 10 65535\r\n", false, true, 2000000);
	if (res < 0) {
		ws->configured = false;
		return -2;
	}
	res = send_command_robot(ws, "SV1 T S 360000 10 500 0 10 65535\r\n", false, true, 2000000);
	if (res < 0) {
		ws->configured = false;
		return -3;
	}
	res = send_command_robot(ws, "SV1 Z S 2000000 50 500 0 50 35000\r\n", false, true, 2000000);
	if (res < 0) {
		ws->configured = false;
		return -4;
	}
	ws->configured = true;
	return 0;
}

static int communicate_robot(struct robot_workspace * ws, const char * command, bool await_completion, char * response, int response_max_len, bool check_OK, int timeout) {
	int res;
	char buf[1024];
	int len, copy_len;
	if (ws == NULL) return -1;
	if (!ws->configured) {
		res = config_robot(ws);
		if (res < 0) return -2;
	}
	len = strlen(command);
	if (command[len-2] != '\r' || command[len-1] != '\n') {
		pdebug("robot: invalid termination of command\n");
		return -3;
	}
	pthread_mutex_lock(&ws->busy_mutex);
	//TODO flush input
	//pdebug("robot: sending %s", command);
	res = send_comms(ws->comms_ws, command, len);
	if (res < 0 || res != len) {
		pthread_mutex_unlock(&ws->busy_mutex);
		return -4;
	}
	// get command acknowledgment
	//   first get command back
	res = recv_until_comms(ws->comms_ws, buf, 1024, '\n', timeout);
	if (res <= 0) {
		pdebug("robot: no acknowledgment\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -5;
	}
	buf[res] = 0;
	//pdebug("robot: got %s", buf);
	if (strncmp(buf, command, len)) {
		pdebug("robot: bad command ack\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -6;
	}
	//   second get OK/data or not OK
	res = recv_until_comms(ws->comms_ws, buf, 1024, '\n', timeout);
	if (res <= 0) {
		pdebug("robot: no return\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -7;
	}
	buf[res] = 0;
	//pdebug("robot: got %s", buf);
	if (strncmp(buf, "1:", 2)) {
		pdebug("robot: bad response\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -8;
	}
	if (check_OK && strncmp(buf+2, "OK", 2)) {
		pdebug("robot: unable to complete command\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -9;
	}
	// copy response after 1: and remove \r and \n at the end
	if (!await_completion && response != NULL) {
		if (res-2-2 <= response_max_len) copy_len = res-2-2;
		else copy_len = response_max_len;
		strncpy(response, buf+2, copy_len);
	}
	if (!await_completion) {
		pthread_mutex_unlock(&ws->busy_mutex);
		return 0;
	}

	// get completion signal of inform feature
	//   first get command back
	res = recv_until_comms(ws->comms_ws, buf, 1024, '\n', timeout);
	if (res <= 0) {
		pdebug("robot: no response\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -10;
	}
	buf[res] = 0;
	//pdebug("robot: got %s", buf);
	if (strncmp(buf, command, len)) {
		pdebug("robot: bad response\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -11;
	}
	//   second get data
	res = recv_until_comms(ws->comms_ws, buf, 1024, '\n', timeout);
	if (res <= 0) {
		pdebug("robot: no response\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -12;
	}
	buf[res] = 0;
	//pdebug("robot: got %s", buf);
	if (strncmp(buf, "1:", 2)) {
		pdebug("robot: bad response\n");
		pthread_mutex_unlock(&ws->busy_mutex);
		return -13;
	}
	// copy response after 1: and remove \r and \n at the end
	if (response != NULL) {
		if (res-2-2 <= response_max_len) copy_len = res-2-2;
		else copy_len = response_max_len;
		strncpy(response, buf+2, copy_len);
	}
	pthread_mutex_unlock(&ws->busy_mutex);
	return 0;
}

static int send_command_robot(struct robot_workspace * ws, const char * command, bool await_completion, bool check_OK, int timeout) {
	return communicate_robot(ws, command, await_completion, NULL, 0, check_OK, timeout);
}

static int send_query_robot(struct robot_workspace * ws, const char * command, char * response, int response_max_len, bool check_OK, int timeout) {
	return communicate_robot(ws, command, false, response, response_max_len, check_OK, timeout);
}

int reset_robot(struct robot_workspace * ws) {
	return send_command_robot(ws, "RS1\r\n", false, true, 2000000);
}

int retrieve_position_robot(struct robot_workspace * ws, float * r, float * theta, float * z, bool * moving) {
	char data[100];
	char * tmp;
	int res;
	uint32_t status;
	res = send_query_robot(ws, "RQ1\r\n", data, sizeof(data), false, 2000000);
	if (res < 0) return res;
	*r = strtof(data+9, &tmp)*25.4;
	*theta = strtof(tmp, &tmp);
	*z = strtof(tmp, NULL)*25.4;
	status = strtoul(data, NULL, 16);
	*moving = ((status>>10) & 1) == 1;
	return 0;
}

int get_position_robot(struct robot_workspace * ws, float * r, float * theta, float * z, bool * moving) {
	if (ws->thread_running) {
		*r = ws->r;
		*theta = ws->theta;
		*z = ws->z;
		*moving = ws->moving;
		if (ws->thread_error) return -1;
		else return 0;
	} else {
		return retrieve_position_robot(ws, r, theta, z, moving);
	}
}

void * status_thread_robot(void * workspace) {
	struct robot_workspace * ws = (struct robot_workspace *) workspace;
	int res;
	ws->thread_running = true;
	while (1) {
		nanosleep((const struct timespec[]){{0, 200000000}}, NULL);
		if (ws == NULL || !ws->configured) continue;
		res = retrieve_position_robot(ws, &ws->r, &ws->theta, &ws->z, &ws->moving);
		ws->thread_error = res < 0;
	}
}

int launch_status_thread_robot(struct robot_workspace * ws) {
	int res;
	pthread_t thread;
	res = pthread_create(&thread, NULL, status_thread_robot, (void *) ws);
	if (res < 0) return -1;
	pthread_detach(thread);
	return 0;
}

int move_robot(struct robot_workspace * ws, enum axis_robot axis, float pos) {
	char command[1024];
	strcpy(command, "MV1 ");
	switch (axis) {
		case r: strcpy(command+strlen(command), "R "); break;
		case theta: strcpy(command+strlen(command), "T "); break;
		case z: strcpy(command+strlen(command), "Z "); break;
	}
	sprintf(command+strlen(command), "S %.4f\r\n", axis == theta ? pos : pos/25.4);
	return send_command_robot(ws, command, false, true, 2000000);
}

int move_r_robot(struct robot_workspace * ws, float pos) {
	return move_robot(ws, r, pos);
}

int move_theta_robot(struct robot_workspace * ws, float pos) {
	return move_robot(ws, theta, pos);
}

int move_z_robot(struct robot_workspace * ws, float pos) {
	return move_robot(ws, z, pos);
}

int load_station_robot(struct robot_workspace * ws, int station, float * r, float * theta, float * z, float * drop) {
	char data[100], command[100];
	char * tmp;
	int res;
	snprintf(command, 10, "RD1 %d\r\n", station);
	res = send_query_robot(ws, command, data, sizeof(data), false, 2000000);
	if (res < 0) return res;
	*r = strtof(data, &tmp)*25.4;
	*theta = strtof(tmp, &tmp);
	*z = strtof(tmp, &tmp)*25.4;
	strtof(tmp, &tmp); // ignore decimal slot pitch
	*drop = strtof(tmp, NULL)*25.4;
	return 0;
}

int define_station_robot(struct robot_workspace * ws, int station, float r, float theta, float z, float drop) {
	char command[1024];
	sprintf(command, "WS1 %d %.4f %.4f %.4f 0 %.4f 1 0\r\n", station, r/25.4, theta, z/25.4, drop/25.4);
	return send_command_robot(ws, command, false, true, 2000000);
}

int get_object_robot(struct robot_workspace * ws, int station) {
	char command[1024];
	sprintf(command, "GS1 %d 1 S\r\n", station);
	return send_command_robot(ws, command, false, true, 2000000);
}

int put_object_robot(struct robot_workspace * ws, int station) {
	char command[1024];
	sprintf(command, "PS1 %d 1 S\r\n", station);
	return send_command_robot(ws, command, false, true, 2000000);
}

int wait_while_busy_robot(struct robot_workspace * ws, uint64_t timeout) {
	int res;
	const uint32_t granularity = 500000;
	float r, theta, z;
	bool moving;
	uint64_t i = 0;
	pdebug("robot: waiting while busy...\n");
	while (i*granularity < timeout) {
		// wait in the first place to give time to status_thread to update status
		// granularity must be > status_thread period
		nanosleep((const struct timespec[]){{0, granularity*1000}}, NULL);
		i++;
		res = get_position_robot(ws, &r, &theta, &z, &moving);
		if (res < 0) return -1;
		if (!moving) {
			pdebug("robot: target reached\n");
			return 0;
		}
	}
	pdebug("robot: timeout while waiting for not busy\n");
	return -2;
}

