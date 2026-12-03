/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef vat_h
#define vat_h

#include "comms.h"

struct vat_workspace {
	struct comms_workspace * comms_ws;
	pthread_mutex_t busy;
	float p, target_p, aperture, target_aperture;
	uint8_t status;
	bool thread_running, exit, thread_p_error, thread_target_p_error, thread_aperture_error, thread_target_aperture_error, thread_status_error;
	int thread_address;
};

struct vat_workspace * init_vat(const char *, const char *, const int);
void free_vat(struct vat_workspace *);
int config_vat(struct vat_workspace *, int, float);
int launch_get_data_thread_vat(struct vat_workspace *, int);
int act_valve_vat(struct vat_workspace *, int, bool);
int get_p_vat(struct vat_workspace *, int, float *);
int get_target_p_vat(struct vat_workspace *, int, float *);
int set_target_p_vat(struct vat_workspace *, int, float);
int get_aperture_vat(struct vat_workspace *, int, float *);
int get_target_aperture_vat(struct vat_workspace *, int, float *);
int set_target_aperture_vat(struct vat_workspace *, int, float);
int get_status_vat(struct vat_workspace *, int, uint8_t *);
int zero_sensor_vat(struct vat_workspace *, int);
int learn_vat(struct vat_workspace *, int);


#endif /* vat_h */
