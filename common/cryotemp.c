/*
 * Copyright (c) 2019-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "cryotemp.h"
#include "debugging.h"

struct cryotemp_workspace * init_cryotemp(const char * name, const char * ip_address) {
	struct cryotemp_workspace * ws;
	int res;
	ws = (struct cryotemp_workspace *) malloc(sizeof(struct cryotemp_workspace));
	memset(ws, 0, sizeof(struct cryotemp_workspace));
	ws->modbus_ws = init_modbus(name, TCP);
	res = new_modbus(ws->modbus_ws, ip_address);
	if (res != 0) {
		free_modbus(ws->modbus_ws);
		free(ws);
		return NULL;
	}
	connect_modbus(ws->modbus_ws);
	return ws;
}

int get_data_cryotemp(struct cryotemp_workspace * ws) {
	int res;
	int i;
	uint16_t buf[8]; //TODO should be as big as the buffer in get_modbus
	uint32_t temp_u;
	if (ws == NULL) return -1;
	//pdebug("cryotemp: get_data_cryotemp\n");
	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x0000, 8, buf, 50000);
	if (res < 0) return -2;
	for (i=0; i<res/2; i++) {
		temp_u = (buf[2*i+1]<<16) + buf[2*i];
		memcpy(&ws->temps[i], &temp_u, 4);
		//pdebug("cryotemp: temp %d = %.1f K\n", i, ws->temps[i]);
	}
	return 0;
}
