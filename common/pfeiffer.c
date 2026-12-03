/*
 * Copyright (c) 2020-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "convergence.h"

struct pfeiffer_workspace * init_pfeiffer(const char * name, const char * ip_address, const int port) {
	struct pfeiffer_workspace * ws;
	int res;
	ws = (struct pfeiffer_workspace *) malloc(sizeof(struct pfeiffer_workspace));
	memset(ws, 0, sizeof(struct pfeiffer_workspace));
	ws->comms_ws = init_comms(name, TCP);
	res = new_comms(ws->comms_ws, ip_address, port);
	if (res < 0) {
		free_pfeiffer(ws);
		return NULL;
	}
	connect_comms(ws->comms_ws);
	pthread_mutex_init(&ws->busy, NULL);
	ws->thread_addresses = (int *) malloc(0);
	ws->thread_pressures = (float *) malloc(0);
	ws->thread_error = (bool *) malloc(0);
	return ws;
}

void free_pfeiffer(struct pfeiffer_workspace * ws) {
	if (ws->thread_running) {
		ws->exit = true;
	} else {
		free_comms(ws->comms_ws);
		free(ws->thread_addresses);
		free(ws->thread_pressures);
		free(ws->thread_error);
		free(ws);
	}
	// actual free called by watchdog thread before exiting
}

static int checksum_pfeiffer(char * telegram, const int length) {
	int i;
	int cs = 0;
	for (i=0; i<length-4; i++) {
		cs += telegram[i];
	}
	return cs%256;
}

int ask_p_pfeiffer(struct pfeiffer_workspace * ws, const int address) {
	char * telegram;
	int proto_length = 14;
	int data_length = 2;
	int cs;
	int res;
	if (address == 0) return -1;
	//pdebug("ask_p_pfeiffer addr %d\n", address);
	telegram = (char *) malloc(proto_length+data_length);
	memset(telegram, 0, proto_length+data_length);
	// add +1 for null character of snprintf
	snprintf(telegram+0,  3+1, "%03d", address%1000);
	snprintf(telegram+3,  2+1, "00");
	snprintf(telegram+5,  3+1, "740");
	snprintf(telegram+8,  2+1, "02");
	snprintf(telegram+10, data_length+1, "=?");
	cs = checksum_pfeiffer(telegram, proto_length+data_length);
	snprintf(telegram+10+data_length, 3+1, "%03d", cs);
	telegram[proto_length+data_length-1] = 13;
	res = send_comms(ws->comms_ws, telegram, proto_length+data_length);
	free(telegram);
	if (res < 0) return -2;
	return 0;
}

int read_p_pfeiffer(struct pfeiffer_workspace * ws, const int address, float * p) {
	char * telegram;
	int rcvd_addr;
	int rcvd_param;
	float rcvd_p;
	int zero = '0';
	int exponent;
	char p_char[10];
	int len;
	int rcvd_cs, calc_cs;
	if (address == 0) return -1;
	//pdebug("read_p_pfeiffer addr %d\n", address);
	telegram = (char *) malloc(25);
	memset(telegram, 0, 25);
	len = recv_until_comms(ws->comms_ws, telegram, 25, '\r', 100000);
	if (len <= 0) {
		pdebug("pfeiffer: no response from addr %d\n", address);
		free(telegram);
		return -2;
	}
	rcvd_addr = (telegram[0]-zero)*100 + (telegram[1]-zero)*10 + (telegram[2]-zero);
	if (rcvd_addr != address) {
		pdebug("pfeiffer: got bad address\n");
		free(telegram);
		return -3;
	}
	rcvd_param = (telegram[5]-zero)*100 + (telegram[6]-zero)*10 + (telegram[7]-zero);
	if (rcvd_param != 740) {
		pdebug("pfeiffer: got bad param485\n");
		free(telegram);
		return -4;
	}
	//len includes the CR at the end
	rcvd_cs = (telegram[len-4]-zero)*100 + (telegram[len-3]-zero)*10 + (telegram[len-2]-zero);
	calc_cs = checksum_pfeiffer(telegram, len);
	if (rcvd_cs != calc_cs) {
		printf("pfeiffer: bad checksum; received %d, expected %d\n", rcvd_cs, calc_cs);
		free(telegram);
		return -5;
	}
	p_char[0] = telegram[10];
	p_char[1] = '.';
	p_char[2] = telegram[11];
	p_char[3] = telegram[12];
	p_char[4] = telegram[13];
	p_char[5] = 'E';
	exponent = (telegram[14]-zero)*10 + (telegram[15]-zero) - 20;
	snprintf(p_char+6, 4, "%+03d", exponent%100);
	rcvd_p = strtof(p_char, NULL);
	free(telegram);
	*p = rcvd_p;
	return 0;
}

static int add_thread_address(struct pfeiffer_workspace * ws, int address) {
	pthread_mutex_lock(&ws->busy);
	ws->thread_nb_addresses++;
	ws->thread_addresses = (int *) realloc(ws->thread_addresses, ws->thread_nb_addresses * sizeof(int));
	ws->thread_pressures = (float *) realloc(ws->thread_pressures, ws->thread_nb_addresses * sizeof(float));
	ws->thread_error = (bool *) realloc(ws->thread_error, ws->thread_nb_addresses * sizeof(bool));
	if (ws->thread_addresses == NULL || ws->thread_pressures == NULL || ws->thread_error == NULL) {
		pdebug("pfeiffer: insufficient memory\n");
		pthread_mutex_unlock(&ws->busy);
		return -1;
	}
	ws->thread_addresses[ws->thread_nb_addresses - 1] = address;
	ws->thread_pressures[ws->thread_nb_addresses - 1] = -1;
	pthread_mutex_unlock(&ws->busy);
	return 0;
}

static int retrieve_p(struct pfeiffer_workspace * ws, const int address, float * p) {
	int res;
	res = ask_p_pfeiffer(ws, address);
	if (res < 0) return -1;
	res = read_p_pfeiffer(ws, address, p);
	if (res < 0) return -2;
	return 0;
}

int get_p_pfeiffer(struct pfeiffer_workspace * ws, const int address, float * p) {
	int i;
	if (ws->thread_running) {
		for (i=0; i<ws->thread_nb_addresses; i++) {
			if (ws->thread_addresses[i] == address) break;
		}
		if (i == ws->thread_nb_addresses) add_thread_address(ws, address);
		*p = ws->thread_pressures[i];
		if (ws->thread_error[i]) return -1;
		else return 0;
	} else return retrieve_p(ws, address, p);
}

static void * get_data_thread(void * workspace) {
	struct pfeiffer_workspace * ws = (struct pfeiffer_workspace *) workspace;
	int res;
	ws->thread_running = true;
	while (1) {
		pthread_mutex_lock(&ws->busy);
		if (ws->exit) {
			ws->thread_running = false;
			pthread_mutex_unlock(&ws->busy);
			free_pfeiffer(ws);
			return NULL;
		}
		for (int i=0; i<ws->thread_nb_addresses; i++) {
			res = retrieve_p(ws, ws->thread_addresses[i], &ws->thread_pressures[i]);
			ws->thread_error[i] = res < 0;
		}
		pthread_mutex_unlock(&ws->busy);
		// sleep to get a chance to acquire the lock to add_thread_address
		nanosleep((const struct timespec[]){{0, 10000}}, NULL);
	}
}

int launch_get_data_thread_pfeiffer(struct pfeiffer_workspace * ws) {
	int res;
	pthread_t thread;
	res = pthread_create(&thread, NULL, get_data_thread, (void *) ws);
	if (res < 0) return -1;
	pthread_detach(thread);
	return 0;
}


