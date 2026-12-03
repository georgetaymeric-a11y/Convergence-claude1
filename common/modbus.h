/*
 * Copyright (c) 2019-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef modbus_h
#define modbus_h

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "comms.h"

#define MODBUS_TCP_DEFAULT_PORT 502
#define MODBUS_TCP_SLAVE 0xFF
#define MAX_UDP_SIZE 1500

struct modbus_workspace {
	uint16_t t_id;
	struct comms_workspace * comms_ws;
	pthread_mutex_t busy;
};

struct modbus_workspace * init_modbus(const char *, enum comms_protocol proto);
void free_modbus(struct modbus_workspace *);
int new_modbus(struct modbus_workspace *, const char *);
int connect_modbus(struct modbus_workspace *);
int read_bits_0x01_modbus(struct modbus_workspace *, uint16_t, uint16_t, uint16_t *, int);
int read_input_bits_0x02_modbus(struct modbus_workspace *, uint16_t, uint16_t, uint16_t *, int);
int read_registers_0x03_modbus(struct modbus_workspace *, uint16_t, uint16_t, uint16_t *, int);
int read_input_registers_0x04_modbus(struct modbus_workspace *, uint16_t, uint16_t, uint16_t *, int);
int write_bit_0x05_modbus(struct modbus_workspace *, uint16_t, uint16_t, uint16_t *, int);
int write_register_0x06_modbus(struct modbus_workspace *, uint16_t, uint16_t *, int);
int write_registers_0x10_modbus(struct modbus_workspace *, uint16_t, uint16_t, uint16_t *, int);

int request_canopen_modbus(struct modbus_workspace *, bool, uint16_t, uint8_t, uint16_t, uint8_t *, uint16_t *);
int get_canopen_modbus(struct modbus_workspace *, uint32_t *, uint16_t, int);

#endif /* modbus_h */
