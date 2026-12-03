/*
 * Copyright (c) 2019-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef cryotemp_h
#define cryotemp_h

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#include "modbus.h"

struct cryotemp_workspace {
	struct modbus_workspace * modbus_ws;
	float temps[4];
};

struct cryotemp_workspace * init_cryotemp(const char *, const char *);
int connect_cryotemp(struct cryotemp_workspace *);
int get_data_cryotemp(struct cryotemp_workspace *);

#endif /* cryotemp_h */
