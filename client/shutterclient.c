/*
 * Copyright (c) 2022-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "shutterclient.h"

#include <string.h>

void write_32b(uint8_t * dst, uint32_t word_32b) {
	dst[0] = (word_32b >> 24) & 0xff;
	dst[1] = (word_32b >> 16) & 0xff;
	dst[2] = (word_32b >>  8) & 0xff;
	dst[3] = (word_32b >>  0) & 0xff;
}

void write_16b(uint8_t * dst, uint16_t word_16b) {
	dst[0] = (word_16b >>  8) & 0xff;
	dst[1] = (word_16b >>  0) & 0xff;
}

uint16_t read_16b(uint8_t * dst) {
	return (uint16_t) 0 | ((uint16_t) dst[0] << 8) | ((uint16_t) dst[1] << 0);
}

uint32_t read_32b(uint8_t * dst) {
	return (uint32_t) 0 | ((uint32_t) dst[0] << 24) | ((uint32_t) dst[1] << 16) | ((uint32_t) dst[2] << 8) | ((uint32_t) dst[3] << 0);
}

void * status_thread_shutterclient(void * workspace) {
	struct shutterclient_workspace * sc_ws = (struct shutterclient_workspace *) workspace;
	int res;
	while (1) {
		res = retrieve_shutters_shutterclient(sc_ws);
		sc_ws->thread_error = res < 0;
		nanosleep((const struct timespec[]){{0, 50000000}}, NULL);
	}
}

struct shutterclient_workspace * init_shutterclient(const char * shutter_ip, const int port) {
	struct shutterclient_workspace * sc_ws;
	int res;

	sc_ws = (struct shutterclient_workspace *) malloc(sizeof(struct shutterclient_workspace));
	memset(sc_ws, 0, sizeof(struct shutterclient_workspace));

	sc_ws->comms_ws = init_comms("shutterclient", TCP);
	new_comms(sc_ws->comms_ws, shutter_ip, port);

	res = connect_comms(sc_ws->comms_ws);
	if (res < 0) pdebug("shutterclient: error connecting to shutter\n");

	pthread_mutex_init(&sc_ws->mutex, NULL);

	pthread_t t;
	res = pthread_create(&t, NULL, status_thread_shutterclient, (void *) sc_ws);
	if (res < 0) {
		perror("client: pthread_create status_thread_shutterclient");
		exit(1);
	}
	pthread_detach(t);

	return sc_ws;
}

void free_shutterclient(struct shutterclient_workspace * sc_ws) {
	free_comms(sc_ws->comms_ws);
	free(sc_ws);
}

struct shuttertable_workspace * init_shuttertable_shutterclient(uint16_t nb_events) {
	struct shuttertable_workspace * st_ws = (struct shuttertable_workspace *) malloc(sizeof(struct shuttertable_workspace));
	memset(st_ws, 0, sizeof(struct shuttertable_workspace));
	st_ws->nb_events = nb_events;
	st_ws->command = (uint8_t *) malloc(6 + 2 + 5*st_ws->nb_events);
	memset(st_ws->command, 0, 6 + 2 + 5*st_ws->nb_events);
	strncpy((char *) st_ws->command, "table:", 7);
	write_16b(st_ws->command + 6, st_ws->nb_events);
	st_ws->command_i = 8;
	return st_ws;
}

void free_shuttertable_shutterclient(struct shuttertable_workspace * st_ws) {
	free(st_ws->command);
	free(st_ws);
}

void new_event_command_shutterclient(struct shuttertable_workspace * st_ws, float delay, uint8_t shutters) {
	uint32_t ticks = lroundf(delay*10);
	write_32b((uint8_t *) st_ws->command + st_ws->command_i, ticks);
	st_ws->command[st_ws->command_i + 4] = shutters;
	st_ws->command_i += 5;
}


int verify_table(const struct shuttertable_workspace * st_ws, const uint8_t * recv_buf, const uint32_t recv_buf_length) {
	uint32_t res;
	struct shuttertable_workspace * recv_st_ws;
	unsigned int nb_events;
	unsigned int event_nb;
	unsigned int ticks;
	unsigned int shutters;
	uint32_t recv_buf_i;
	int chars_read;
	res = sscanf((char *) recv_buf, "nb_events %d; %n", &nb_events, &recv_buf_i);
	if (res != 1) return -1;
	recv_st_ws = init_shuttertable_shutterclient(nb_events);
	res = 1;
	while (res && recv_buf_i < recv_buf_length) {
		res = sscanf((char *) recv_buf + recv_buf_i, "event %u, delay %u, shutters 0x%02x; %n", &event_nb, &ticks, &shutters, &chars_read);
		recv_buf_i += chars_read;
		if (res != 3) {
			free_shuttertable_shutterclient(recv_st_ws);
			return -2;
		}
		//pdebug("got event %d, ticks %lu, shutters 0x%02x\n", event_nb, ticks, shutters);
		new_event_command_shutterclient(recv_st_ws, ticks/10., shutters);
	}
	res = memcmp(st_ws->command, recv_st_ws->command, st_ws->command_i);
	if (res != 0) {
		free_shuttertable_shutterclient(recv_st_ws);
		return -3;
	}
	free_shuttertable_shutterclient(recv_st_ws);
	return 0;
}

int submit_table_shutterclient(struct shutterclient_workspace * sc_ws, struct shuttertable_workspace * st_ws) {
	int res;
	int recv_buf_alloc;
	uint8_t * recv_buf;

	pthread_mutex_lock(&sc_ws->mutex);
	res = send_comms(sc_ws->comms_ws, (char *) st_ws->command, st_ws->command_i);
	if (res < 0) {
		pthread_mutex_unlock(&sc_ws->mutex);
		pdebug("shutterclient: error sending table command %d\n", res);
		return -1;
	}

	res = send_comms(sc_ws->comms_ws, "print\n", 6);
	if (res < 0) {
		pthread_mutex_unlock(&sc_ws->mutex);
		pdebug("shutterclient: error sending print command %d\n", res);
		return -2;
	}

	recv_buf_alloc = 17 + 46*st_ws->nb_events + 2;
	recv_buf = (uint8_t *) malloc(recv_buf_alloc);
	res = recv_until_comms(sc_ws->comms_ws, (char *) recv_buf, recv_buf_alloc, '\n', 100000);
	pthread_mutex_unlock(&sc_ws->mutex);
	if (res < 0) {
		pdebug("shutterclient: error reading table %d\n", res);
		free(recv_buf);
		return -3;
	}

	res = verify_table(st_ws, recv_buf, res);
	if (res < 0) {
		pdebug("shutterclient: received table does not match %d\n", res);
		free(recv_buf);
		return -4;
	}

	free(recv_buf);
	return 0;
}

int start_table_shutterclient(struct shutterclient_workspace * sc_ws) {
	int res;
	char recv_buf[50];
	pthread_mutex_lock(&sc_ws->mutex);
	res = send_comms(sc_ws->comms_ws, "start\n", 6);
	if (res < 0) {
		pdebug("shutterclient: error sending start command %d\n", res);
		pthread_mutex_unlock(&sc_ws->mutex);
		return -1;
	}
	res = recv_until_comms(sc_ws->comms_ws, recv_buf, sizeof(recv_buf), '\n', 100000);
	pthread_mutex_unlock(&sc_ws->mutex);
	if (res < 0) {
		pdebug("shutterclient: error receiving start acknowledgment %d\n", res);
		return -2;
	}
	if (!strncmp("started", recv_buf, 7)) return 0;
	else return -3;
}

int stop_table_shutterclient(struct shutterclient_workspace * sc_ws) {
	int res;
	char recv_buf[50];
	pthread_mutex_lock(&sc_ws->mutex);
	res = send_comms(sc_ws->comms_ws, "stop\n", 5);
	if (res < 0) {
		pdebug("shutterclient: error sending stop command %d\n", res);
		pthread_mutex_unlock(&sc_ws->mutex);
		return -1;
	}
	res = recv_until_comms(sc_ws->comms_ws, recv_buf, sizeof(recv_buf), '\n', 1000000);
	pthread_mutex_unlock(&sc_ws->mutex);
	if (res < 0) {
		pdebug("shutterclient: error receiving stop acknowledgment %d\n", res);
		return -2;
	}
	recv_buf[res] = 0;
	if (!strncmp("stopped", recv_buf, 7)) return 0;
	else {
		pdebug("shutterclient: unable to stop. got %s instead of stopped\n", recv_buf);
		return -3;
	}
}

int act_shutterclient(struct shutterclient_workspace * sc_ws, uint8_t shutter, bool state) {
	int res;
	char command[9];
	char recv_buf[50];
	sprintf(command, "act:%d:%d\n", shutter % 8, state?1:0);
	pthread_mutex_lock(&sc_ws->mutex);
	res = send_comms(sc_ws->comms_ws, command, 8);
	if (res < 0) {
		pdebug("shutterclient: error sending %s command %d\n", command, res);
		pthread_mutex_unlock(&sc_ws->mutex);
		return -1;
	}
	res = recv_until_comms(sc_ws->comms_ws, recv_buf, sizeof(recv_buf), '\n', 100000);
	pthread_mutex_unlock(&sc_ws->mutex);
	if (res < 0) {
		pdebug("shutterclient: error receiving act acknowledgment %d\n", res);
		return -2;
	}
	if (!strncmp("acted", recv_buf, 5)) return 0;
	else return -3;
}

int retrieve_shutters_shutterclient(struct shutterclient_workspace * sc_ws) {
	int res, i;
	char shutters_s[10];
	pthread_mutex_lock(&sc_ws->mutex);
	res = send_comms(sc_ws->comms_ws, "get_shutters\n", 13);
	if (res < 0) {
		pdebug("shutterclient: error sending get_shutters command %d. reconnnecting...\n", res);
		connect_comms(sc_ws->comms_ws);
		pthread_mutex_unlock(&sc_ws->mutex);
		return -1;
	}
	res = recv_until_comms(sc_ws->comms_ws, shutters_s, sizeof(shutters_s), '\n', 1000000);
	if (res < 0) {
		pdebug("shutterclient: error reading shutters %d. reconnnecting...\n", res);
		connect_comms(sc_ws->comms_ws);
		pthread_mutex_unlock(&sc_ws->mutex);
		return -3;
	}
	pthread_mutex_unlock(&sc_ws->mutex);
	//pdebug("shutterclient: %s", shutters_s);
	sc_ws->shuttering = shutters_s[0]=='1';
	sc_ws->shutters = 0;
	for (i=0; i<8; i++) {
		sc_ws->shutters |= (shutters_s[i+1]=='1'?1:0) << i;
	}
	return 0;

}

uint8_t get_shutters_shutterclient(struct shutterclient_workspace * sc_ws, bool * shuttering) {
	if (shuttering != NULL) *shuttering = sc_ws->shuttering;
	return sc_ws->shutters;
}

int wait_while_shuttering_shutterclient(struct shutterclient_workspace * sc_ws, bool * run, uint64_t timeout) {
	const uint32_t granularity = 200000;
	uint64_t i = 0;
	pdebug("shutterclient: waiting while shuttering...\n");
	while (i*granularity/1000000 < timeout && *run) {
		// wait in the first place to give time to status_thread to update status
		// granularity must be > status_thread period
		nanosleep((const struct timespec[]){{0, granularity*1000}}, NULL);
		i++;
		if (sc_ws->thread_error) return -1;
		if (!sc_ws->shuttering) return 0;
	}
	if (!(*run)) {
		pdebug("shutterclient: interrupted while waiting to end shuttering\n");
		return 1;
	} else {
		pdebug("shutterclient: timeout while waiting to end shuttering\n");
		return -2;
	}
}


/*
	for (j=0; j<sizeof(buf); j++) {
		pdebug("0x%02x ", buf[j]);
	}
	pdebug("\n");
*/
