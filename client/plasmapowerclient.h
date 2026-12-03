/*
 * Copyright (c) 2022-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PLASMAPOWERCLIENT_H
#define PLASMAPOWERCLIENT_H

#include "common/rio.h"
#include "common/config_parser.h"

enum pp_type {mdx, rfpp, pdc};

struct pp_workspace {
	enum pp_type type;
	const char * name;
	void * ws;
};

struct ppclient_workspace {
	struct client_workspace * c_ws;
	int nb_plasma_power;
	struct pp_workspace ** plasma_power;
	struct rio_workspace * rio_ws;
	float ps_water_flow_max, ps_water_flow_min;
	float * flow;
};

struct ppclient_workspace * init_ppclient(struct client_workspace *, struct config_workspace *, float *);
void free_ppclient(struct ppclient_workspace *);
int get_nb_ppclient(struct ppclient_workspace *);
enum pp_type get_type_ppclient(struct ppclient_workspace *, int);
const char * get_name_ppclient(struct ppclient_workspace *, int);
int get_id_ppclient(struct ppclient_workspace *, const char *);
int set_reg_ppclient(struct ppclient_workspace *, int, int);
int set_value_reg_ppclient(struct ppclient_workspace *, int, int, float);
int power_on_ppclient(struct ppclient_workspace *, int);
int power_off_ppclient(struct ppclient_workspace *, int);
void set_readings_ppclient(struct ppclient_workspace *);
bool get_error_readings_ppclient(struct ppclient_workspace *, int);
float get_float_reading_ppclient(struct ppclient_workspace *, int, int);
bool get_bool_reading_ppclient(struct ppclient_workspace *, int, int);
bool open_water_ppclient(struct ppclient_workspace *);
bool close_water_ppclient(struct ppclient_workspace *);

#endif // PLASMAPOWERCLIENT_H
