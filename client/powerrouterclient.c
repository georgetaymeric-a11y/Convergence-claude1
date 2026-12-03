/*
 * Copyright (c) 2022-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdint.h>

#include "powerrouterclient.h"

static void set_bit(uint16_t * word, uint8_t bit) {
	*word |= 1<<bit;
}

static void clear_bit(uint16_t * word, uint8_t bit) {
	*word &= ~(1<<bit);
}

static bool get_bit(uint16_t word, uint8_t bit) {
	return (word>>bit)&1;
}

static int connect_source(uint8_t source, uint8_t ps, uint16_t * relays) {
	if (relays == NULL) {
		pdebug("prclient: invalid relays pointer\n");
		return -1;
	}
	if (source < 1 || source > 8) {
		pdebug("prclient: invalid source %d\n", source);
		return -2;
	}
	if (ps < 1 || ps > 6) {
		pdebug("prclient: invalid plasma power %d\n", ps);
		return -3;
	}
	//pdebug("prclient: connecting source %d to plasma power %d...\n", source, ps);
	if (source == 1 && ps == 1) {
		set_bit(relays, 10);
		return 0;
	}
	if (source == 2 && ps == 1) {
		clear_bit(relays, 10);
		return 0;
	}
	if (source == 2 && ps == 2) {
		set_bit(relays, 10);
		set_bit(relays, 5);
		return 0;
	}
	if (source == 3 && ps == 2) {
		set_bit(relays, 4);
		clear_bit(relays, 5);
		return 0;
	}
	if (source == 4 && ps == 2) {
		clear_bit(relays, 9);
		clear_bit(relays, 4);
		clear_bit(relays, 5);
		return 0;
	}
	if (source == 4 && ps == 3) {
		set_bit(relays, 9);
		set_bit(relays, 3);
		return 0;
	}
	if (source == 5 && ps == 3) {
		clear_bit(relays, 8);
		clear_bit(relays, 3);
		return 0;
	}
	if (source == 5 && ps == 4) {
		set_bit(relays, 8);
		set_bit(relays, 2);
		set_bit(relays, 1);
		return 0;
	}
	if (source == 6 && ps == 4) {
		clear_bit(relays, 2);
		set_bit(relays, 1);
		return 0;
	}
	if (source == 7 && ps == 4) {
		clear_bit(relays, 7);
		clear_bit(relays, 1);
		return 0;
	}
	if (source == 7 && ps == 5) {
		set_bit(relays, 7);
		set_bit(relays, 0);
		return 0;
	}
	if (source == 8 && ps == 5) {
		clear_bit(relays, 6);
		clear_bit(relays, 0);
		return 0;
	}
	if (source == 8 && ps == 6) {
		set_bit(relays, 6);
		return 0;
	}
	pdebug("prclient: invalid combination of source %d and plasma power %d\n", source, ps);
	return -10;
}

static int interpret_relays(uint16_t relays, uint8_t * sources) {
	if (sources == NULL) {
		pdebug("prclient: invalid sources pointer\n");
		return -1;
	}
	memset(sources, 0, 8*sizeof(uint8_t));
	if (get_bit(relays, 10)) sources[0] = 1;
	if (!get_bit(relays, 10)) sources[1] = 1;
	if (get_bit(relays, 10) && get_bit(relays, 5)) sources[1] = 2;
	if (get_bit(relays, 4) && !get_bit(relays, 5)) sources[2] = 2;
	if (!get_bit(relays, 9) && !get_bit(relays, 4) && !get_bit(relays, 5)) sources[3] = 2;
	if (get_bit(relays, 9) && get_bit(relays, 3)) sources[3] = 3;
	if (!get_bit(relays, 8) && !get_bit(relays, 3)) sources[4] = 3;
	if (get_bit(relays, 8) && get_bit(relays, 2) && get_bit(relays, 1)) sources[4] = 4;
	if (!get_bit(relays, 2) && get_bit(relays, 1)) sources[5] = 4;
	if (!get_bit(relays, 7) && !get_bit(relays, 1)) sources[6] = 4;
	if (get_bit(relays, 7) && get_bit(relays, 0)) sources[6] = 5;
	if (!get_bit(relays, 6) && !get_bit(relays, 0)) sources[7] = 5;
	if (get_bit(relays, 6)) sources[7] = 6;
	return 0;
}

struct prclient_workspace * init_prclient(struct rio_workspace * rio_ws, struct config_workspace * config) {
	struct prclient_workspace * prclient_ws = (struct prclient_workspace *) malloc(sizeof(struct prclient_workspace));
	memset(prclient_ws, 0, sizeof(struct prclient_workspace));
	prclient_ws->rio_ws = rio_ws;
	pthread_mutex_init(&prclient_ws->mutex, NULL);
	char relay_config_prefix[50] = "power_relay_00";
	for (int i=0; i<11; i++) {
		snprintf(relay_config_prefix+12, 3, "%02d", i);
		prclient_ws->relays_configs[i].slot = get_int_value_config(config, strcpy(relay_config_prefix+14, "_slot")-14);
		prclient_ws->relays_configs[i].channel = get_int_value_config(config, strcpy(relay_config_prefix+14, "_channel")-14);
	}
	return prclient_ws;
}

void set_relays_prclient(struct prclient_workspace * ws) {
	pthread_mutex_lock(&ws->mutex);
	uint16_t relay_state;
	for (int i=0; i<11; i++) {
		select_datum_rio(ws->rio_ws, ws->relays_configs[i].slot, ws->relays_configs[i].channel, &relay_state);
		if (relay_state) set_bit(&ws->relays_state, i);
		else clear_bit(&ws->relays_state, i);
	}
	pthread_mutex_unlock(&ws->mutex);
	interpret_relays(ws->relays_state, ws->outputs);
}

int get_power_prclient(struct prclient_workspace * ws, uint8_t source) {
	if (source > 8) return -1;
	return ws->outputs[source];
}

int set_power_prclient(struct prclient_workspace * ws, uint8_t source, uint8_t power) {
	int res;
	pthread_mutex_lock(&ws->mutex);
	uint16_t relays_state_tmp = ws->relays_state;
	res = connect_source(source, power, &relays_state_tmp);
	if (res < 0) {
		pthread_mutex_unlock(&ws->mutex);
		return -1;
	}
	for (int i=0; i<11; i++) {
		res = set_bit_rio(ws->rio_ws, get_bit(relays_state_tmp, i), ws->relays_configs[i].slot, ws->relays_configs[i].channel);
		if (res < 0) {
			pthread_mutex_unlock(&ws->mutex);
			return -2;
		}
	}
	ws->relays_state = relays_state_tmp;
	pthread_mutex_unlock(&ws->mutex);
	return 0;
}
