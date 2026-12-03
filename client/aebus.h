/*
 * Copyright (c) 2026-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef aebus_h
#define aebus_h

#include <stdint.h>

struct comms_workspace;

struct aebus_workspace {
	struct comms_workspace * comms_ws;
	uint8_t address;
};

struct aebus_workspace * init_aebus(const char *, const char *, int, uint8_t);
void free_aebus(struct aebus_workspace *);
int query_aebus(struct aebus_workspace *, uint8_t, const uint8_t *, uint8_t, unsigned char **, int *);
int command_aebus(struct aebus_workspace *, uint8_t, const uint8_t *, int);
const char * describe_csr_aebus(uint8_t);

#endif /* aebus_h */
