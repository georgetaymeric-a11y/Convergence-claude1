/*
 * Copyright (c) 2025-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include <string.h>

#include "heat_ps.h"

#define HEAT_PS_TCP_PORT 8003

struct heat_ps_workspace * init_heat_ps(const char * name, const char * ip_address) {
	struct heat_ps_workspace * ws;
	int res;
	ws = (struct heat_ps_workspace *) malloc(sizeof(struct heat_ps_workspace));
	memset(ws, 0, sizeof(struct heat_ps_workspace));
	ws->comms_ws = init_comms(name, TCP);
	res = new_comms(ws->comms_ws, ip_address, HEAT_PS_TCP_PORT);
	if (res < 0) {
		free_heat_ps(ws);
		return NULL;
	}
	connect_comms(ws->comms_ws);
	pthread_mutex_init(&ws->busy, NULL);
	return ws;
}

void free_heat_ps(struct heat_ps_workspace * ws) {
	if (ws->thread_running) {
		ws->exit = true;
	} else {
		free_comms(ws->comms_ws);
		free(ws);
	}
	// actual free called by watchdog thread before exiting
}

static int send_command(struct heat_ps_workspace * ws, const char * command) {
	//printf("sending command %s\n", command);
	int res = send_comms(ws->comms_ws, command, strlen(command));
	if (res != strlen(command)) return -1;
	return 0;
}

static int send_query(struct heat_ps_workspace * ws, const char * command, char * response, int len, int timeout) {
	int res;

	res = send_command(ws, command);
	if (res < 0) return -1;

	res = recv_until_comms(ws->comms_ws, response, len, '\n', timeout);
	if (res < 0) return -2;

	response[len - 1] = 0;

	return 0;
}

int set_on_heat_ps(struct heat_ps_workspace * ws) {
	char command[] = "OUTPUT:STATE 1\n";
	pthread_mutex_lock(&ws->busy);
	int res = send_command(ws, command);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int set_off_heat_ps(struct heat_ps_workspace * ws) {
	char command[] = "OUTPUT:STATE 0\n";
	pthread_mutex_lock(&ws->busy);
	int res = send_command(ws, command);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int retrieve_value(struct heat_ps_workspace * ws, const char * command, float * value) {
	char buf[50];
	int res;

	res = send_query(ws, command, buf, sizeof(buf), 1000000);
	if (res < 0) return -1;

	char * endptr;
	*value = strtof(buf, &endptr);
	if (endptr == buf && *value == 0) return -2;

	// printf("%s ----> %.3e\n", command, *value);
	return 0;
}

int retrieve_voltage(struct heat_ps_workspace * ws, float * value) {
	return retrieve_value(ws, "MEASURE:VOLTAGE?\n", value);
}

int retrieve_voltage_sp(struct heat_ps_workspace * ws, float * value) {
	return retrieve_value(ws, ":VOLTAGE?\n", value);
}

int retrieve_current(struct heat_ps_workspace * ws, float * value) {
	return retrieve_value(ws, "MEASURE:CURRENT?\n", value);
}

int retrieve_current_sp(struct heat_ps_workspace * ws, float * value) {
	return retrieve_value(ws, ":CURRENT?\n", value);
}

int retrieve_voltage_protection(struct heat_ps_workspace * ws, float * value) {
	return retrieve_value(ws, ":VOLTAGE:PROTECTION:LEVEL?\n", value);
}

int set_voltage_heat_ps(struct heat_ps_workspace * ws, float voltage) {
	char command[50];
	sprintf(command, ":VOLTAGE %.2f\n", voltage);
	pthread_mutex_lock(&ws->busy);
	int res = send_command(ws, command);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int set_current_heat_ps(struct heat_ps_workspace * ws, float voltage) {
	char command[50];
	sprintf(command, ":CURRENT %.2f\n", voltage);
	pthread_mutex_lock(&ws->busy);
	int res = send_command(ws, command);
	pthread_mutex_unlock(&ws->busy);
	return res;
}

int set_voltage_protection_heat_ps(struct heat_ps_workspace * ws, float voltage) {
        char command[50];
        sprintf(command, ":VOLTAGE:PROTECTION:LEVEL %.2f\n", voltage);
        pthread_mutex_lock(&ws->busy);
        int res = send_command(ws, command);
        pthread_mutex_unlock(&ws->busy);
        return res;
}

int get_voltage_heat_ps(struct heat_ps_workspace * ws, float * voltage) {
	if (ws->thread_running) {
		*voltage = ws->thread_voltage;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_voltage(ws, voltage);
}

int get_voltage_sp_heat_ps(struct heat_ps_workspace * ws, float * voltage) {
	if (ws->thread_running) {
		*voltage = ws->thread_voltage_sp;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_voltage_sp(ws, voltage);
}

int get_current_heat_ps(struct heat_ps_workspace * ws, float * current) {
	if (ws->thread_running) {
		*current = ws->thread_current;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_current(ws, current);
}

int get_current_sp_heat_ps(struct heat_ps_workspace * ws, float * current) {
	if (ws->thread_running) {
		*current = ws->thread_current_sp;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_current_sp(ws, current);
}

int get_voltage_protection_heat_ps(struct heat_ps_workspace * ws, float * voltage) {
        if (ws->thread_running) {
                *voltage = ws->thread_voltage_protection;
                if (ws->thread_error) return -1;
                else return 0;
        } else return retrieve_voltage_protection(ws, voltage);
}

int retrieve_state_heat_ps(struct heat_ps_workspace * ws, bool * state) {
	char response[50];
	int res = send_query(ws, "OUTPUT:STATE?\n", response, sizeof(response), 1000000);
	if (res < 0) return -1;
	response[res - 1] = 0;
	char * endptr;
	int value = strtol(response, &endptr, 10);
	if (endptr == response && value == 0) return -2;
	*state = value;
	// printf("OUTPUT:STATE?\n ----> %d\n", *state);
	return 0;
}

int get_state_heat_ps(struct heat_ps_workspace * ws, bool * state) {
	if (ws->thread_running) {
		*state = ws->thread_state;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_state_heat_ps(ws, state);
}

static void * get_data_thread(void * workspace) {
	struct heat_ps_workspace * ws = (struct heat_ps_workspace *) workspace;
	int res;
	ws->thread_running = true;
	while (1) {
		pthread_mutex_lock(&ws->busy);
		if (ws->exit) {
			ws->thread_running = false;
			pthread_mutex_unlock(&ws->busy);
			free_heat_ps(ws);
			return NULL;
		}
		bool thread_error = false;
		res = retrieve_voltage(ws, &ws->thread_voltage);
		thread_error = thread_error || res < 0;
		res = retrieve_voltage_sp(ws, &ws->thread_voltage_sp);
		thread_error = thread_error || res < 0;
		res = retrieve_current(ws, &ws->thread_current);
		thread_error = thread_error || res < 0;
		res = retrieve_current_sp(ws, &ws->thread_current_sp);
		thread_error = thread_error || res < 0;
		res = retrieve_voltage_protection(ws, &ws->thread_voltage_protection);
		thread_error = thread_error || res < 0;
		res = retrieve_state_heat_ps(ws, &ws->thread_state);
		thread_error = thread_error || res < 0;
		ws->thread_error = thread_error;
		pthread_mutex_unlock(&ws->busy);
		nanosleep((const struct timespec[]) {{0, 100000000}}, NULL);
	}
}

int launch_get_data_thread_heat_ps(struct heat_ps_workspace * ws) {
	int res;
	pthread_t thread;
	res = pthread_create(&thread, NULL, get_data_thread, (void *) ws);
	if (res < 0) return -1;
	pthread_detach(thread);
	return 0;
}
