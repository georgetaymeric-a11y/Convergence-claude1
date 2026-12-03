/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "mfc.h"

#define MFC_TIMEOUT 1000000

void invert_words(uint16_t * src, uint16_t * dst) {
        dst[0] = src[1];
        dst[1] = src[0];
}

struct modbus_workspace * init_mfc(const char * name, const char * ip_address) {
	struct modbus_workspace * ws;
	int res;
	ws = init_modbus(name, TCP);
	res = new_modbus(ws, ip_address);
	if (res < 0) {
		free_modbus(ws);
		return NULL;
	}
	connect_modbus(ws);
	return ws;
}

int free_mfc(struct modbus_workspace * ws) {
	free_modbus(ws);
	return 0;
}

int get_temp_mfc(struct modbus_workspace * ws, float * temp) {
	uint16_t inverted[2];
	int res;
	res = read_input_registers_0x04_modbus(ws, 0x4002, 2, inverted, MFC_TIMEOUT);
	if (res < 0) return -1;
	invert_words(inverted, (uint16_t *) temp);
	return 0;
}

int set_flow_sp_mfc(struct modbus_workspace * ws, float sp) {
	uint16_t inverted[2];
	invert_words((uint16_t *) &sp, inverted);
	return write_registers_0x10_modbus(ws, 0xA000, 2, inverted, MFC_TIMEOUT);
}

int get_flow_sp_mfc(struct modbus_workspace * ws, float * sp) {
	uint16_t inverted[2];
	int res;
	res = read_registers_0x03_modbus(ws, 0xA000, 2, inverted, MFC_TIMEOUT);
	if (res < 0) return -1;
	invert_words(inverted, (uint16_t *) sp);
	return 0;
}

int get_flow_mfc(struct modbus_workspace * ws, float * flow) {
	uint16_t inverted[2];
	int res;
	res = read_input_registers_0x04_modbus(ws, 0x4000, 2, inverted, MFC_TIMEOUT);
	if (res < 0) return -1;
	invert_words(inverted, (uint16_t *) flow);
	return 0;
}

int get_valve_mfc(struct modbus_workspace * ws, int8_t * open) {
	// open 1 if opened, 0 if closed, -1 if controlled by flow setpoint
	int res;
	uint16_t closed_status, opened_status;
	//close valve
	res = read_bits_0x01_modbus(ws, 0xE002, 1, &closed_status, MFC_TIMEOUT);
	if (res < 0) return -1;
	//open_valve
	res = read_bits_0x01_modbus(ws, 0xE001, 1, &opened_status, MFC_TIMEOUT);
	if (res < 0) return -2;
	if (closed_status && !opened_status) *open = 0;
	else if (!closed_status && opened_status) *open = 1;
	else *open = -1;
	return 0;
}

int valve(struct modbus_workspace * ws, bool open) {
	int res;
	uint16_t closed_status = !open ? 0xff00 : 0x0000;
	uint16_t opened_status = open ? 0xff00 : 0x0000;
	//close valve
	res = write_bit_0x05_modbus(ws, 0xE002, 1, &closed_status, MFC_TIMEOUT);
	if (res < 0) return -1;
	//open_valve
	res = write_bit_0x05_modbus(ws, 0xE001, 1, &opened_status, MFC_TIMEOUT);
	if (res < 0) return -2;
	return 0;
}

int open_valve_mfc(struct modbus_workspace * ws) {
	return valve(ws, true);
}

int close_valve_mfc(struct modbus_workspace * ws) {
	return valve(ws, false);
}

int zero_flow_mfc(struct modbus_workspace * ws) {
	uint16_t value = 0xff00;
	return write_bit_0x05_modbus(ws, 0xE003, 1, &value, MFC_TIMEOUT);
}

int reset_mfc(struct modbus_workspace * ws) {
	uint16_t value = 0xff00;
	return write_bit_0x05_modbus(ws, 0xE000, 1, &value, MFC_TIMEOUT);
}
