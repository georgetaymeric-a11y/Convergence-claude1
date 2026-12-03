/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "airdist.h"

#define AIRDIST_TIMEOUT 10000

struct airdist_workspace * init_airdist(const char * name, const char * ip_address) {
	struct airdist_workspace * ws;
	int res;
	ws = (struct airdist_workspace *) malloc(sizeof(struct airdist_workspace));
	memset(ws, 0, sizeof(struct airdist_workspace));
	ws->modbus_ws = init_modbus(name, TCP);
	res = new_modbus(ws->modbus_ws, ip_address);
	if (res!=0) {
		free_modbus(ws->modbus_ws);
		free(ws);
		return NULL;
	}
	connect_modbus(ws->modbus_ws);
	ws->data_size = 2*sizeof(uint16_t); // 2*16 = 32 bits
	ws->data = (uint16_t *) malloc(ws->data_size);
	return ws;
}

int act_valve_airdist(struct airdist_workspace * ws, uint16_t valve, bool open) {
	int res;
	uint16_t state;
	if (ws == NULL) return -1;

	memcpy(ws->diagnosis_old, ws->diagnosis, sizeof(ws->diagnosis));
	res = read_registers_0x03_modbus(ws->modbus_ws, 0x100, 1, &(ws->diagnosis[0]), AIRDIST_TIMEOUT);
	if (res < 0) return res;
	res = read_registers_0x03_modbus(ws->modbus_ws, 0x101, 1, &(ws->diagnosis[1]), AIRDIST_TIMEOUT);
	if (res < 0) return res;
	res = read_registers_0x03_modbus(ws->modbus_ws, 0x102, 1, &(ws->diagnosis[2]), AIRDIST_TIMEOUT);
	if (res < 0) return res;
	if (ws->diagnosis[0] != 0 || ws->diagnosis[1] != 0 || ws->diagnosis[2] != 0) {
		pdebug("airdist: diagnosis %04x%04x%04x (old was %04x%04x%04x)\n", ws->diagnosis[0], ws->diagnosis[1], ws->diagnosis[2], ws->diagnosis_old[0], ws->diagnosis_old[1], ws->diagnosis_old[3]);
	}

	state = open ? 0xff00 : 0x0000;
	pdebug("airdist: valve=%d(0x%x), state=%x, open=%x\n", valve, valve, state, open);
	res = write_bit_0x05_modbus(ws->modbus_ws, valve, 1, &state, AIRDIST_TIMEOUT);
	if (res < 0) return -2;
	return 0;
}

int read_valves_airdist(struct airdist_workspace * ws) {
	int res;
	//pdebug("airdist: read_valves_airdist\n");

	memcpy(ws->diagnosis_old, ws->diagnosis, sizeof(ws->diagnosis));
	res = read_registers_0x03_modbus(ws->modbus_ws, 0x100, 3, ws->diagnosis, AIRDIST_TIMEOUT);
	if (res < 0) return res;
	if (ws->diagnosis[0] != 0 || ws->diagnosis[1] != 0 || ws->diagnosis[2] != 0) {
		pdebug("airdist: diagnosis %04x%04x%04x (old was %04x%04x%04x)\n", ws->diagnosis[0], ws->diagnosis[1], ws->diagnosis[2], ws->diagnosis_old[0], ws->diagnosis_old[1], ws->diagnosis_old[3]);
	}

	res = read_bits_0x01_modbus(ws->modbus_ws, 0, ws->data_size*8, ws->data, AIRDIST_TIMEOUT);
	if (res < 0) return res;
	/*
	int i;
	pdebug("airdist: ntohs(data)=%04x%04x\n", ntohs(ws->data[1]), ntohs(ws->data[0]));
	pdebug("");
	for (i=0; i<32; i++) pdebug_bare("%02d ", i);
	pdebug_bare("\n");
	pdebug("");
	for (i=0; i<32; i++) pdebug_bare("%2d ", (ntohs(ws->data[i/16])>>(i%16))&0x1);
	pdebug_bare("\n");
	*/
	return 0;
}

int select_valve_airdist(struct airdist_workspace * ws, uint16_t valve, bool * state) {
	// open is true, closed is false
	if (valve > ws->data_size*8) return -1;
	*state = (ntohs(ws->data[valve/16])>>(valve%16)) & 0x1;
	return 0;
}

int get_valve_status_airdist(struct airdist_workspace * ws, uint16_t valve, int8_t * state) {
	// open is 0, closed is 3
	bool open;
	int res;
	res = select_valve_airdist(ws, valve, &open);
	if (res < 0) return -1;
	*state = open ? 0 : 3; // normally closed
	return 0;
}
