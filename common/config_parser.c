/*
 * Copyright (c) 2021-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#define _POSIX_C_SOURCE 200809L
#include <string.h>

#include "config_parser.h"
#include "debugging.h"

void free_config_item(struct config_item * ci) {
	free(ci->name);
	free(ci->value);
	free(ci);
}

void free_config(struct config_workspace * config) {
	for (int i=0; i<config->nb_items; i++) free_config_item(&config->items[i]);
	free(config->items);
	free(config->not_available);
	free(config);
};

struct config_workspace * init_config() {
	struct config_workspace * ws = (struct config_workspace *) malloc(sizeof(struct config_workspace));
	memset(ws, 0, sizeof(struct config_workspace));
	ws->not_available = strdup("NA");
	return ws;
}

int read_file_config(const char * filename, char ** buf) {
	int buf_size = 1024;
	int file;
	int position;
	int res;
	file = open(filename, O_RDONLY);
	if (file < 0) {
		perror("config_parser: open");
		return -1;
	}
	*buf = (char *) malloc(buf_size);
	position = 0;
	res = 1;
	while (res > 0) {
		res = pread(file, *buf+position, buf_size-position, position);
		if (res > 0) {
		       position += res;
		       if (position == buf_size) {
			       buf_size += 1024;
			       *buf = (char *) realloc(*buf, buf_size);
		       }
		}
		if (res < 0) {
			perror("config_parser: pread");
			return -2;
		}
	}
	(*buf)[position] = 0;
	return 0;
}

int load_config(struct config_workspace * ws, const char * filename) {
	char * buf;
	int res;
	char * name;
	char * value;
	int i, j;
	res = read_file_config(filename, &buf);
	if (res < 0) {
		printf("error reading config file %s\n", filename);
		return -1;
	}
	i = 0;
	j = 0;
	while (buf[j] != 0) {
		// ignore white space
		while (buf[j] == ' ' || buf[j] == '\t' || buf[j] == '\n' || buf[j] == '\r') j++;
		i = j;
		// if brackets, ignore line
		if (buf[j] == '[') {
			while (buf[j] != '\n' && buf[j] != '\r' && buf[j] != 0) j++;
			j++;
		}
		i = j;
		// search for equal (=) sign
		while (buf[j] != '=' && buf[j] != '\n' && buf[j] != '\r' && buf[j] != 0) j++;
		if (buf[j] == '\n' || buf[j] == '\r') {
			i = j + 1;
			continue;
		}
		if (i == j) continue;
		name = strndup(buf+i, j-i);
		i = j + 1;
		// search for end of item
		while (buf[j] != '#' && buf[j] != '\n' && buf[j] != '\r' && buf[j] != 0) j++;
		if (i == j) {
			free(name);
			continue;
		}
		value = strndup(buf+i, j-i);
		// if value ended with a comment, go to end of line
		if (buf[j] == '#') while (buf[j] != '\n' && buf[j] != '\r' && buf[j] != 0) j++;
		if (buf[j] != 0) i = j + 1;
		ws->nb_items++;
		ws->items = (struct config_item *) realloc(ws->items, ws->nb_items*sizeof(struct config_item));
		ws->items[ws->nb_items-1].name = name;
		ws->items[ws->nb_items-1].value = value;
	}
	free(buf);
	return 0;
}

struct config_workspace * get_configuration(const char * filename) {
	struct config_workspace * config = init_config();
	if (load_config(config, filename) < 0) {
		free_config(config);
		pdebug("config_parser: error loading config file\n");
		return NULL;
	}
	//print_config(ws->config);
	return config;
}

const char * get_string_value_config(struct config_workspace * ws, const char * name) {
	int i;
	for (i=0; i<ws->nb_items; i++) {
		if (!strcmp(ws->items[i].name, name)) return ws->items[i].value;
	}
	pdebug("config_parser: config item %s not found\n", name);
	return ws->not_available;
}

int get_int_value_config(struct config_workspace * ws, const char * name) {
	int i, j;
	for (i=0; i<ws->nb_items; i++) {
		if (!strcmp(ws->items[i].name, name)) {
			for (j=0; ws->items[i].value[j]!=0; j++) {
				// if not digit, minus sign, or whitespace, then it's invalid
				if ((ws->items[i].value[j]<'0' || ws->items[i].value[j]>'9') && ws->items[i].value[j]!='+' && ws->items[i].value[j]!='-' && ws->items[i].value[j]!=' ' && ws->items[i].value[j]!='\t') {
				       pdebug("config_parser: invalid value of config item %s\n", name);
				       return 0;
			       }
			}
			return atoi(ws->items[i].value);
		}
	}
	pdebug("config_parser: config item %s not found\n", name);
	return 0;
}

float get_float_value_config(struct config_workspace * ws, const char * name) {
	int i, j;
	for (i=0; i<ws->nb_items; i++) {
		if (!strcmp(ws->items[i].name, name)) {
			for (j=0; ws->items[i].value[j]!=0; j++) {
				// if not digit, minus sign, or whitespace, then it's invalid
				if ((ws->items[i].value[j]<'0' || ws->items[i].value[j]>'9') && ws->items[i].value[j]!='+' && ws->items[i].value[j]!='-' && ws->items[i].value[j]!='.' && ws->items[i].value[j]!='e' && ws->items[i].value[j]!='E' && ws->items[i].value[j]!=' ' && ws->items[i].value[j]!='\t') {
				       pdebug("config_parser: invalid value of config item %s\n", name);
				       return 0;
			       }
			}
			return atof(ws->items[i].value);
		}
	}
	pdebug("config_parser: config item %s not found\n", name);
	return 0;
}

void print_config(struct config_workspace * ws) {
	for (int i=0; i<ws->nb_items; i++) pdebug("name=%s, value=%s\n", ws->items[i].name, ws->items[i].value);
}
