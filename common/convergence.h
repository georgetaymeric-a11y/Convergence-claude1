/*
 * Copyright (c) 2019-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef convergence_h
#define convergence_h

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <math.h>
#include <sys/time.h>

#include "config_parser.h"
#include "modbus.h"
#include "rio.h"
#include "comms.h"
#include "cryotemp.h"
#include "airdist.h"
#include "debugging.h"
#include "vat.h"
#include "pfeiffer.h"

#define CONTROLLER_LISTEN_PORT 3491
#define SHUTTER_LISTEN_PORT 3493
#define UDP_PORT 3492
#define BROADCAST_ADDR "255.255.255.255"
#define REQUEST_STRING_LENGTH 50
// We hard code the status maximum length limit based on the protocol: 1-byte for status datagram length
// We use unsigned char casts on datagram when needed
#define STATUS_MAX_LENGTH 255

#ifndef BYTE_TO_BINARY_PATTERN
	#define BYTE_TO_BINARY_PATTERN "%c%c%c%c %c%c%c%c"
	#define BYTE_TO_BINARY(byte)  \
	(byte & 0x80 ? '1' : '0'), \
	(byte & 0x40 ? '1' : '0'), \
	(byte & 0x20 ? '1' : '0'), \
	(byte & 0x10 ? '1' : '0'), \
	(byte & 0x08 ? '1' : '0'), \
	(byte & 0x04 ? '1' : '0'), \
	(byte & 0x02 ? '1' : '0'), \
	(byte & 0x01 ? '1' : '0')
#endif /* BYTE_TO_BINARY_PATTERN */

struct request {
	char * name;
	struct request * next;
	void (* func)(void *, char *);
	void * target;
	char * param;
	bool active;
};

struct data_source {
	const char * name;
	struct data_source * next;
	void (* func)(struct data_source *);
	void * target;
	void * data_target;
	bool active;
};

struct chamber_link {
	const char * name;
	struct chamber * chamber0, * chamber1;
	bool closed_valve_on;
	int8_t closed_valve;
	void (* open_valve)(void *, char *);
	void (* close_valve)(void *, char *);
	void (* get_ds_trans_valve)(struct data_source *);
};

struct chamber {
	struct workspace * ws;
	const char * name;
	void * config;
	unsigned char num_links;
	struct chamber_link ** links;
	bool closed_cryo_to_prim_v_on;
	uint8_t closed_cryo_to_prim_v;
	bool closed_cryo_vent_v_on;
	uint8_t closed_cryo_vent_v;
	bool closed_to_prim_v_on;
	uint8_t closed_to_prim_v;
	bool closed_to_cryo_v_on;
	uint8_t closed_to_cryo_v;
	bool closed_vent_v_on;
	uint8_t closed_vent_v;
	bool running_cryo;
	bool cryo_temp_on;
	float cryo_temp;
	bool fr_p_on;
	float fr_p;
	bool cryo_pi_p_on;
	float cryo_pi_p;
	void * specific;
	int (* specific_build_status)(struct chamber *, char **, int *, int);
	int (* specific_parse_status)(struct chamber *, char *, int, int);
	void (* specific_dump_ws)(struct chamber *);
	void (* create_requests)(void *, struct request **);
	void (* open_to_prim_v)(void *, char *);
	void (* close_to_prim_v)(void *, char *);
	void (* open_to_cryo_v)(void *, char *);
	void (* close_to_cryo_v)(void *, char *);
	void (* open_vent_v)(void *, char *);
	void (* close_vent_v)(void *, char *);
	void (* open_cryo_to_prim_v)(void *, char *);
	void (* close_cryo_to_prim_v)(void *, char *);
	void (* open_cryo_vent_v)(void *, char *);
	void (* close_cryo_vent_v)(void *, char *);
	void (* start_cryo)(void *, char *);
	void (* stop_cryo)(void *, char *);
	void (* get_ds_fr_p)(struct data_source *);
	void (* get_ds_cryo_pi_p)(struct data_source *);
	void (* get_ds_prim_v)(struct data_source *);
	void (* get_ds_cryo_v)(struct data_source *);
	void (* get_ds_vent_v)(struct data_source *);
	void (* get_ds_cryo_to_prim_v)(struct data_source *);
	void (* get_ds_cryo_vent_v)(struct data_source *);
	void (* get_ds_cryo_temp)(struct data_source *);
	void (* get_ds_running_cryo)(struct data_source *);
	void (* get_ds_running_prim)(struct data_source *);
	void (* get_ds_specific)(struct data_source *);
};

struct pump {
	struct workspace * ws;
	const char * name;
	void * config;
	bool closed_inlet_v_on;
	uint8_t closed_inlet_v;
	bool running;
	bool p_on;
	float p;
	void * specific;
	int (* specific_build_status)(struct pump *, char **, int *, int);
	int (* specific_parse_status)(struct pump *, char *, int, int);
	void (* specific_dump_ws)(struct pump *);
	void (* get_ds_p)(struct data_source *);
	void (* get_ds_inlet_v)(struct data_source *);
	void (* get_ds_running)(struct data_source *);
	void (* get_ds_specific)(struct data_source *);
	void (* open_inlet_pump)(void *, char *);
	void (* close_inlet_pump)(void *, char *);
	void (* start_pump)(void *, char *);
	void (* stop_pump)(void *, char *);
};

struct workspace {
	void * specific;
	struct config_workspace * config;
	int num_pumps;
	struct pump ** pumps;
	int num_chambers;
	struct chamber ** chambers;
	struct data_source * data_sources;
	struct request * request_queue;
	char * request_string;
	int request_string_alloced;
	struct timeval request_string_ts;
	char * status;
	int status_alloced;
	uint8_t status_len;
};

struct workspace * create_workspace();
void dump_ws(struct workspace *);
void dump_p(struct workspace *);
struct chamber * init_chamber_common(struct workspace *, const char *, int);
struct chamber_link * new_link_chamber(const char *, struct chamber *, struct chamber *);
struct pump * init_pump(struct workspace *, const char *);
void init_devices(struct workspace *);
void create_components(struct workspace *);
void init_components(struct workspace *);
void config_components(struct workspace *);
void create_request(struct request **, void *, const char *, const char *, void (*)(void *, char *));
void create_requests(struct workspace *);
void print_requests(struct workspace *);
void create_data_sources(struct workspace *);
void create_data_source(struct data_source **, void *, const char *, const char *, void (*)(struct data_source *), void *);
void treat_requests(struct workspace *);
void activate_request(struct workspace *);
int write_status_datum(char **, int *, void *, int, int, bool);
int read_status_datum(char *, int, void *, int, int, bool);
int get_status(struct comms_s_workspace *, char *, uint8_t *);
void build_status(struct workspace *);
void parse_status(struct workspace *);

// Utils
void realloc_if_needed(char **, int *, int, int);
char bool_to_bit(char, bool, char);
bool bit_to_bool(char, char);
float frexpf10(float, int *);

#endif /* convergence_h */
