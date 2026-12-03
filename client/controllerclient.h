/*
 * Copyright (c) 2021-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef CONTROLLERCLIENT_H
#define CONTROLLERCLIENT_H

#include <arpa/inet.h>
#include <fcntl.h>

#include "common/convergence.h"
#include "common/comms.h"

struct controllerclient_workspace {
	struct comms_s_workspace * status_socket;
	struct comms_workspace * requests_socket;
};

struct controllerclient_workspace * init_controllerclient(const char *);
int connect_controllerclient(struct controllerclient_workspace *);
int get_status_controllerclient(struct controllerclient_workspace *, char *, uint8_t *);
int send_command_controllerclient(struct controllerclient_workspace *, const char *, const char *);

#endif // CONTROLLERCLIENT_H
