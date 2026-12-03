/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef data_sources_h
#define data_sources_h

#include "../common/convergence.h"
#include "../controller/controller.h"

int get_p_pfeiffer_ds(struct data_source *, int);
int get_datum_rio_ds(struct data_source *, int, int, int);
int get_valve_status_air_ds(struct data_source *, int);
int get_valve_status_rio_air_ds(struct data_source *, int, int, int, int, int, int);
void get_datum_cryotemp_ds(struct data_source *, int);
void get_water_flow_ds(struct controller_workspace *, int, int, int, float, float, float, float, float *);

#endif /* data_sources_h */
