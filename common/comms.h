/*
 * Copyright (c) 2021-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef COMMS_H
#define COMMS_H

#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <sys/select.h>

#include "utils.h"
#include "debugging.h"

#define BACKLOG_SERVER 10

enum comms_protocol {TCP, UDP};

struct comms_workspace {
	enum comms_protocol protocol;
	const char * name;
	bool error;
	bool exit;
	int socket;
	struct sockaddr_in server_addr;
	const char * remote_ip;
	int port;
	pthread_mutex_t * mutex;
};


struct comms_s_workspace {
	enum comms_protocol protocol;
	int port;
	int server_socket;
	fd_set * fdset;
	int * client_sockets;
	int nb_client_sockets;
	int last_client_checked;
	struct sockaddr_in server_addr;
	struct sockaddr client_addr;
	pthread_mutex_t * mutex;
	bool error;
};

struct comms_workspace * init_comms(const char *, enum comms_protocol);
void free_comms(struct comms_workspace *);
int new_comms(struct comms_workspace *, const char *, int);
int connect_comms(struct comms_workspace *);
void set_error_comms(struct comms_workspace *);
int send_comms(struct comms_workspace *, const char *, int);
int recv_comms(struct comms_workspace *, char *, int, unsigned long);
int recv_until_comms(struct comms_workspace *, char *, int, char, unsigned long);

struct comms_s_workspace * init_s_comms(enum comms_protocol, int port);
void free_s_comms(struct comms_s_workspace *);
int connect_s_comms(struct comms_s_workspace *);
void remove_client_s_comms(struct comms_s_workspace *, int);
int listen_s_comms(struct comms_s_workspace *);
int get_client_comms(struct comms_s_workspace *);
int recv_s_comms(struct comms_s_workspace *, char *, int, int);

#endif // COMMS_H
