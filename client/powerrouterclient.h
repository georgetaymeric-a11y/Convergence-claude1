/*
 * Copyright (c) 2022-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef POWERROUTERCLIENT_H
#define POWERROUTERCLIENT_H

#include "common/config_parser.h"
#include "common/rio.h"

struct relay_config {
	uint8_t slot;
	uint8_t channel;
};

struct prclient_workspace {
	struct rio_workspace * rio_ws;
	pthread_mutex_t mutex;
	struct relay_config relays_configs[11];
	uint16_t relays_state;
	uint8_t outputs[8];
};

struct prclient_workspace * init_prclient(struct rio_workspace *, struct config_workspace *);
void set_relays_prclient(struct prclient_workspace *);
int get_power_prclient(struct prclient_workspace *, uint8_t);
int set_power_prclient(struct prclient_workspace *, uint8_t, uint8_t);

#endif // POWERROUTERCLIENT_H
