/*
 * Copyright (c) 2024-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef optris_h
#define optris_h

#include "../common/comms.h"

struct optris_workspace {
	struct comms_workspace * comms_ws;
	bool exit;
	bool thread_running;
	bool thread_error;
	float thread_temp;
	pthread_mutex_t busy;
};


struct optris_workspace * init_optris(const char *, const char *);
void free_optris(struct optris_workspace *);
int launch_get_data_thread_optris(struct optris_workspace *);
int get_temp_optris(struct optris_workspace *, float *);

#endif /* optris_h */
