/*
 * Copyright (c) 2024-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include <string.h>

#include "optris.h"

#define OPTRIS_TCP_PORT 2101

struct optris_workspace * init_optris(const char * name, const char * ip_address) {
	struct optris_workspace * ws;
	int res;
	ws = (struct optris_workspace *) malloc(sizeof(struct optris_workspace));
	memset(ws, 0, sizeof(struct optris_workspace));
	ws->comms_ws = init_comms(name, TCP);
	res = new_comms(ws->comms_ws, ip_address, OPTRIS_TCP_PORT);
	if (res < 0) {
		free_optris(ws);
		return NULL;
	}
	connect_comms(ws->comms_ws);
	pthread_mutex_init(&ws->busy, NULL);

	return ws;
}

void free_optris(struct optris_workspace * ws) {
	if (ws->thread_running) {
		ws->exit = true;
	} else {
		free_comms(ws->comms_ws);
		free(ws);
	}
	// actual free called by watchdog thread before exiting
}

static int checksum_optris(char * telegram, const int length) {
	int i;
	char cs = 0;
	for (i = 0; i < length; i++) cs ^= telegram[i];
	return cs;
}

int retrieve_temp(struct optris_workspace * ws, float * temp) {
	unsigned char buf[2];
	int res;

	int attempts = 5;
	buf[0] = 0x01;

	res = send_comms(ws->comms_ws, (char *) buf, 1);
	if (res != 1) return -1;

	res = recv_comms(ws->comms_ws, (char *) buf, 2, 100000000);
	if (res != 2) printf("optris: recv_comms returned %d\n", res);
	if (res != 2) return -2;

	*temp = (buf[0] * 256.0 + buf[1] - 1000) / 10 + 273.15;

	return 0;
}

int get_temp_optris(struct optris_workspace * ws, float * temp) {
	if (ws->thread_running) {
		*temp = ws->thread_temp;
		if (ws->thread_error) return -1;
		else return 0;
	} else return retrieve_temp(ws, temp);
}

static void * get_data_thread(void * workspace) {
	struct optris_workspace * ws = (struct optris_workspace *) workspace;
	int res;
	ws->thread_running = true;
	int errors = 0;
	while (1) {
		pthread_mutex_lock(&ws->busy);
		if (ws->exit) {
			ws->thread_running = false;
			pthread_mutex_unlock(&ws->busy);
			free_optris(ws);
			return NULL;
		}
		res = retrieve_temp(ws, &ws->thread_temp);
		if (res < 0) {
			errors++;
			pdebug("optris: %d errors so far\n", errors);
		} else errors = 0;
		if (errors > 5) {
			pdebug("optris: after 5 attempts, setting thread error\n");
			ws->thread_error = true;
			set_error_comms(ws->comms_ws);
		}
		pthread_mutex_unlock(&ws->busy);
		nanosleep((const struct timespec[]) {{0, 100000000}}, NULL);
	}
}

int launch_get_data_thread_optris(struct optris_workspace * ws) {
	int res;
	pthread_t thread;
	res = pthread_create(&thread, NULL, get_data_thread, (void *) ws);
	if (res < 0) return -1;
	pthread_detach(thread);
	return 0;
}
