/*
 * Copyright (c) 2021-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef CONFIG_PARSER_H
#define CONFIG_PARSER_H

#include <stdlib.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>

#define CONFIG_FILE "/home/spintec-depot/.config/spintec/sputtering.ini"

struct config_item {
	char * name;
	char * value;
};

struct config_workspace {
	struct config_item * items;
	int nb_items;
	char * not_available;
};

struct config_workspace * init_config();
int load_config(struct config_workspace *, const char *);
struct config_workspace * get_configuration(const char *);
const char * get_string_value_config(struct config_workspace *, const char *);
int get_int_value_config(struct config_workspace *, const char *);
float get_float_value_config(struct config_workspace *, const char *);
void print_config(struct config_workspace *);

#endif // CONFIG_PARSER_H
