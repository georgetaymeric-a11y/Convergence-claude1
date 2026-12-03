/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef SHUTTERCLIENT_H
#define SHUTTERCLIENT_H

#include "common/comms.h"

struct shutterclient_workspace {
	struct comms_workspace * comms_ws;
	pthread_mutex_t mutex;
	bool shuttering;
	uint8_t shutters;
	bool thread_error;
};

struct shuttertable_workspace {
	uint16_t nb_events;
	uint8_t * command;
	uint32_t command_i;
};

struct shutterclient_workspace * init_shutterclient(const char *, const int);
void free_shutterclient(struct shutterclient_workspace *);
struct shuttertable_workspace * init_shuttertable_shutterclient(uint16_t);
void free_shuttertable_shutterclient(struct shuttertable_workspace *);
void new_event_command_shutterclient(struct shuttertable_workspace *, float, uint8_t);
int verify_table(const struct shuttertable_workspace *, const uint8_t *, const uint32_t);
int submit_table_shutterclient(struct shutterclient_workspace *, struct shuttertable_workspace *);
int start_table_shutterclient(struct shutterclient_workspace *);
int stop_table_shutterclient(struct shutterclient_workspace *);
int act_shutterclient(struct shutterclient_workspace *, uint8_t, bool);
int retrieve_shutters_shutterclient(struct shutterclient_workspace *);
uint8_t get_shutters_shutterclient(struct shutterclient_workspace *, bool *);
int wait_while_shuttering_shutterclient(struct shutterclient_workspace *, bool *, uint64_t);

#endif // SHUTTERCLIENT_H
