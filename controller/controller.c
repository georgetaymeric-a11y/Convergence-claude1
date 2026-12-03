/*
 * Copyright (c) 2019-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include <signal.h>

#include "controller.h"

unsigned long start, middle1, middle2, end;

static void init_ethernet(struct workspace * ws) {
	struct controller_workspace * c_ws = (struct controller_workspace *) ws->specific;
	int res;

	c_ws->tcp_server = init_s_comms(TCP, CONTROLLER_LISTEN_PORT);
	res = connect_s_comms(c_ws->tcp_server);
	while (res < 0) {
		res = connect_s_comms(c_ws->tcp_server);
		sleep(1);
	}
	listen_s_comms(c_ws->tcp_server);
	pdebug("controller: listening on TCP port %d\n", CONTROLLER_LISTEN_PORT);
	
	c_ws->udp = init_comms("controller broadcast", UDP);
	new_comms(c_ws->udp, BROADCAST_ADDR, UDP_PORT);
	connect_comms(c_ws->udp);
}

static void send_status(struct workspace * ws) {
	struct controller_workspace * c_ws = (struct controller_workspace *) ws->specific;
	int packet_len = 1 + ws->status_len;
	char * packet = (char *) malloc(packet_len);
	int res;
	packet[0] = ws->status_len;
	memcpy(packet+1, ws->status, ws->status_len);
	res = send_comms(c_ws->udp, packet, packet_len);
	if (res < 0) pdebug("controller: error sending status packet\n");
	//pdebug("controller: broadcast by UDP %d bytes to %s:%d\n", packet_len, c_ws->udp->remote_ip, c_ws->udp->port);
	free(packet);
}

static void get_data(struct workspace * ws) {
	struct controller_workspace * c_ws = (struct controller_workspace *) ws->specific;
	// Gather data from gauges, valves and pumps
	struct data_source * ds = ws->data_sources;
	int res;

	//pdebug("controller: getting rio1 data...\n");
	res = get_all_data_rio(c_ws->rio1_ws);
	if (res < 0) pdebug("controller: error getting rio1 data\n");

	//pdebug("controller: getting rio2 data...\n");
	res = get_all_data_rio(c_ws->rio2_ws);
	if (res < 0) pdebug("controller: error getting rio2 data %d\n", res);

	//pdebug("controller: getting airdist data...\n");
	res = read_valves_airdist(c_ws->airdist_ws);
	if (res < 0) pdebug("controller: error getting airdist data %d\n", res);

	//pdebug("controller: getting cryotemp data...\n");
	res = get_data_cryotemp(c_ws->cryotemp_ws);
	if (res < 0) pdebug("controller: error getting cryotemp data: %d\n", res);

	//pdebug("controller: scanning data sources...\n");
	while (ds != NULL) {
		//pdebug("controller: data source %s\n", ds->name);
		if (ds->func != NULL) ds->func(ds);
		ds = ds->next;
	}
}

static void * get_data_thread(void * workspace) {
	struct workspace * ws = (struct workspace *) workspace;
	while (1) {
		get_data(ws);
		build_status(ws);
		send_status(ws);
		//dump_ws(ws);
		nanosleep((const struct timespec[]){{0, 200000000}}, NULL);
	}
	return NULL;
}

static void take_requests(struct workspace * ws) {
	// Read input queue and store requests
	struct controller_workspace * c_ws = (struct controller_workspace *) ws->specific;
	int i;
	bool request_end;
	char char_read;
	int nb_chars_recvd;
	struct timeval now;
	gettimeofday(&now, NULL);
	uint8_t ack[1] = {1};
	int time_diff = 1000000*now.tv_sec + now.tv_usec - 1000000*ws->request_string_ts.tv_sec - ws->request_string_ts.tv_usec;
	if (time_diff > 500000) {
		ws->request_string[0] = 0;
		ws->request_string_ts = now;
	}
	int client_socket = get_client_comms(c_ws->tcp_server);
	if (client_socket < 0) return;
	ws->request_string_ts = now;
	request_end = false;
	i = strlen(ws->request_string);
	//realloc_if_needed(&ws->request_string, &ws->request_string_alloced, available, i);
	while (!request_end && i<REQUEST_STRING_LENGTH-1) {
		nb_chars_recvd = recv(client_socket, &char_read, 1, 0);
		if (nb_chars_recvd <= 0) {
			remove_client_s_comms(c_ws->tcp_server, client_socket);
			return;
		}
		if ((char_read>='A' && char_read<='Z') || (char_read>='a' && char_read<='z') || char_read=='_' || char_read==':' || (char_read>='0' && char_read<='9') || char_read=='-' || char_read=='+' || char_read=='.') {
			// if A-Za-z, underscore, colon, number, period or +/-, then store
			//pdebug("controller: request_string[%d]=%c (0x%02x)\n", i, char_read, char_read);
			ws->request_string[i] = char_read;
			//usleep(50000);
			i++;
		} else if (char_read=='\n' || char_read=='\r') {
			request_end = true;
			send(client_socket, ack, 1, 0);
		}
	}
	ws->request_string[i] = 0;
	if (request_end && ws->request_string[0]!=0) {
		//pdebug("controller: got request_string=%s\n", ws->request_string);
		activate_request(ws);
		ws->request_string[0] = 0;
	}
}

int main() {
	struct workspace * ws;
	struct controller_workspace * c_ws;
	int res;
	pthread_t t;
	sigset_t signal_mask;

	sigemptyset(&signal_mask);
	sigaddset(&signal_mask, SIGPIPE);
	pthread_sigmask(SIG_BLOCK, &signal_mask, NULL);

	c_ws = (struct controller_workspace *) malloc(sizeof(struct controller_workspace));
	memset(c_ws, 0, sizeof(struct controller_workspace));

	ws = create_workspace();
	ws->specific = c_ws;

	pdebug("controller: loading configuration...\n");
	ws->config = get_configuration(CONFIG_FILE);

	pdebug("controller: initializing ethernet...\n");
	init_ethernet(ws);
	
	pdebug("controller: initializing devices...\n");
	init_devices(ws);

	pdebug("controller: creating components...\n");
	create_components(ws);

	pdebug("controller: initializing components...\n");
	init_components(ws);

	pdebug("controller: configuring components...\n");
	config_components(ws);

	pdebug("controller: creating requests...\n");
	create_requests(ws);
	print_requests(ws);

	pdebug("controller: creating data sources...\n");
	create_data_sources(ws);
	
	res = pthread_create(&t, NULL, get_data_thread, (void *) ws);
	if (res < 0) {
		perror("pthread_create get_data_thread");
		exit(1);
	}
	pthread_detach(t);

	while (1) {
		take_requests(ws);
		//security(ws);
		treat_requests(ws);
		//dump_ws(ws);
	}
	return 0;
}

