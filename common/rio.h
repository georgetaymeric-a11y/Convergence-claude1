/*
 * Copyright (c) 2019-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef rio_h
#define rio_h

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#include "modbus.h"
#include "debugging.h"

#define RIO_STATUS_WORD_SIZE 32

enum rio_slot_direction {input, output};
enum rio_slot_type {digital, analog};

struct rio_slot {
	uint16_t pcode;
	enum rio_slot_type type;
	enum rio_slot_direction direction;
	uint16_t offset;
	uint8_t nb_data;
	uint8_t bits_per_datum;
	struct rio_slot * next;
};

struct rio_workspace {
	bool noconfig;
	struct modbus_workspace * modbus_ws;
	struct rio_slot * first_slot;
	uint16_t input[RIO_STATUS_WORD_SIZE];
	uint16_t output[RIO_STATUS_WORD_SIZE];
	unsigned long status_time;
	uint16_t start_input_word_map;
	uint16_t size_input_word_map;
	uint16_t start_output_word_map;
	uint16_t size_output_word_map;
	uint16_t start_input_bit_map;
	uint16_t size_input_bit_map;
	uint16_t start_output_bit_map;
	uint16_t size_output_bit_map;
};

struct rio_workspace * init_rio(const char *, const char *);
void free_rio(struct rio_workspace *);
int connect_rio(struct rio_workspace *);
int get_config_rio(struct rio_workspace *);
void free_config_rio(struct rio_workspace *);
int get_all_data_rio(struct rio_workspace *);
int set_word_rio(struct rio_workspace *, uint16_t, int, int);
int set_bit_rio(struct rio_workspace *, bool, int, int);
int select_datum_rio(struct rio_workspace *, int, int, uint16_t *);

#endif /* rio_h */
