/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef airdist_h
#define airdist_h

#include <stdint.h>
#include <string.h>
#include "modbus.h"

struct airdist_workspace {
	struct modbus_workspace * modbus_ws;
	uint16_t diagnosis[3], diagnosis_old[3];
	uint16_t * data;
	uint16_t data_size;
};

struct airdist_workspace * init_airdist(const char *, const char *);
int act_valve_airdist(struct airdist_workspace *, uint16_t, bool);
int read_valves_airdist(struct airdist_workspace *);
int select_valve_airdist(struct airdist_workspace *, uint16_t, bool *);
int get_valve_status_airdist(struct airdist_workspace *, uint16_t, int8_t *);


#endif /* airdist_h */
