/*
 * Copyright (c) 2024-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "waferhandling.h"

struct robot_stations_workspace * read_stations_wh(struct config_workspace * config) {
	struct robot_stations_workspace * rs = malloc(sizeof(struct robot_stations_workspace));
	rs->nb_stations = 0;
	rs->stations = NULL;

	char station_prefix[50] = "robot_station_1";
	for (int i=0; i<9; i++) {
		station_prefix[14] = '0' + i + 1;

		const char * name = get_string_value_config(config, strcpy(station_prefix+15, "_name")-15);
		if (name == config->not_available) break;

		rs->nb_stations++;
		rs->stations = realloc(rs->stations, sizeof(struct robot_station_workspace) * rs->nb_stations);

		rs->stations[i].name = name;
		rs->stations[i].r = get_float_value_config(config, strcpy(station_prefix+15, "_r")-15);
		rs->stations[i].theta = get_float_value_config(config, strcpy(station_prefix+15, "_theta")-15);
		rs->stations[i].z = get_float_value_config(config, strcpy(station_prefix+15, "_z")-15);
		rs->stations[i].drop = get_float_value_config(config, strcpy(station_prefix+15, "_drop")-15);
	}
	return rs;
}

void free_robot_stations_workspace(struct robot_stations_workspace * rs) {
	// don't free name because its a reference to the config string
	free(rs->stations);
	free(rs);
}

bool valid_location_wh(struct robot_stations_workspace * rs, const char * location) {
	for (int i=0; i<rs->nb_stations; i++) {
		if (!strcmp(rs->stations[i].name, location)) return true;
	}
	return false;
}
