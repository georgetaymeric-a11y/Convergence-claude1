/*
 * Copyright (c) 2020-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef pfeiffer_h
#define pfeiffer_h

#include "convergence.h"

struct pfeiffer_workspace {
	struct comms_workspace * comms_ws;
	bool thread_running, exit;
	int * thread_addresses;
	int thread_nb_addresses;
	bool * thread_error;
	float * thread_pressures;
	pthread_mutex_t busy;
};


struct pfeiffer_workspace * init_pfeiffer(const char *, const char *, const int);
void free_pfeiffer(struct pfeiffer_workspace *);
int launch_get_data_thread_pfeiffer(struct pfeiffer_workspace *);
int get_p_pfeiffer(struct pfeiffer_workspace *, const int, float *);

#endif /* pfeiffer_h */
