/*
 * Copyright (c) 2024-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "config_parser.h"

struct robot_station_workspace {
	const char * name;
	float r, theta, z, drop;
};

struct robot_stations_workspace {
	struct robot_station_workspace * stations;
	int nb_stations;
};

struct robot_stations_workspace * read_stations_wh(struct config_workspace *);
void free_robot_stations_workspace(struct robot_stations_workspace *);
bool valid_location_wh(struct robot_stations_workspace *, const char *);
