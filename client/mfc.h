/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef mfc_h
#define mfc_h

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "../common/modbus.h"

struct modbus_workspace * init_mfc(const char *, const char *);
int free_mfc(struct modbus_workspace *);

int get_temp_mfc(struct modbus_workspace *, float *);
int set_flow_sp_mfc(struct modbus_workspace *, float);
int get_flow_sp_mfc(struct modbus_workspace *, float *);
int get_flow_mfc(struct modbus_workspace *, float *);
int get_valve_mfc(struct modbus_workspace *, int8_t *);
int open_valve_mfc(struct modbus_workspace *);
int close_valve_mfc(struct modbus_workspace *);
int zero_flow_mfc(struct modbus_workspace *);
int reset_mfc(struct modbus_workspace *);


#endif /* mfc_h */
