/*
 * Copyright (c) 2021-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "controllerclient.h"
#include <string.h>

struct controllerclient_workspace * init_controllerclient(const char * controller_ip) {
	struct controllerclient_workspace * ws;

	ws = (struct controllerclient_workspace *) malloc(sizeof(struct controllerclient_workspace));
	memset(ws, 0, sizeof(struct controllerclient_workspace));

	ws->requests_socket = init_comms("controllerclient", TCP);
	new_comms(ws->requests_socket, controller_ip, CONTROLLER_LISTEN_PORT);

	ws->status_socket = init_s_comms(UDP, UDP_PORT);

	return ws;
}

int connect_controllerclient(struct controllerclient_workspace * ws) {
	int res;
	pdebug("controllerclient: connect_controller\n");
	res = connect_comms(ws->requests_socket);
	if (res < 0) pdebug("controllerclient: error connecting to controller port %d\n", ws->requests_socket->port);
	res = connect_s_comms(ws->status_socket);
	if (res < 0) pdebug("controllerclient: error connecting to controller port %d\n", ws->status_socket->port);
	return 0;
}

int send_command_controllerclient(struct controllerclient_workspace * ws, const char * command, const char * param) {
	char * full_command;
	int full_command_len = 0;
	long bytes;
	char buf[1];
	int i;
	if (param == NULL) {
		full_command_len = strlen(command) + 1;
		full_command = (char *) malloc(full_command_len + 1);
		sprintf(full_command, "%s\n", command);
	} else {
		full_command_len = strlen(command) + 1 + strlen(param) + 1;
		full_command = (char *) malloc(full_command_len + 1);
		sprintf(full_command, "%s:%s\n", command, param);
	}
	i = 0;
	while (i<2) {
		i++;
		pdebug("controllerclient: sending %s\n", full_command);
		bytes = send_comms(ws->requests_socket, full_command, strlen(full_command));
		if (bytes < 0 || bytes != strlen(full_command)) {
			pdebug("controllerclient: error sending command\n");
			continue;
		}
		bytes = recv_comms(ws->requests_socket, buf, 1, 1000000);
		if (bytes != 1 || buf[0] != 1) {
			pdebug("controllerclient: no ack or bad ack after command\n");
			continue;
		}
		pdebug("controllerclient: got ack\n");
		free(full_command);
		return 0;
	}
	free(full_command);
	return -10;
}

