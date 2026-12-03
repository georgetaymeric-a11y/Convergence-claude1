/*
 * Copyright (c) 2022-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "../controller/controller.h"
#include "components.h"
#include "data_sources.h"

struct config {
	int rio_run_unit;
	int rio_run_slot;
	int rio_run_channel;
	int rio_water_flow_fb_unit;
	int rio_water_flow_fb_slot;
	int rio_water_flow_fb_channel;
	float rio_water_flow_fb_max_flow;
	float rio_water_flow_fb_min_flow;
	float rio_water_flow_fb_max_voltage;
	float rio_water_flow_fb_min_voltage;
};

// Start/stop

static void start_pump(void * target, char * param __attribute__((unused))) {
	struct pump * pump = (struct pump *) target;
	struct config * config = (struct config *) pump->config;
	run_component(pump->ws->specific, config->rio_run_unit, config->rio_run_slot, config->rio_run_channel, "pump", pump->name, true);
}

static void stop_pump(void * target, char * param __attribute__((unused))) {
	struct pump * pump = (struct pump *) target;
	struct config * config = (struct config *) pump->config;
	run_component(pump->ws->specific, config->rio_run_unit, config->rio_run_slot, config->rio_run_channel, "pump", pump->name, false);
}

// Data source

void get_ds_running(struct data_source * ds) {
	struct config * config = (struct config *) ((struct pump *) ds->target)->config;
	//pdebug("getting data from cryo compressor...\n");
	get_datum_rio_ds(ds, config->rio_run_unit, config->rio_run_slot, config->rio_run_channel);
}

// Specific

static void get_ds_specific(struct data_source * ds) {
	struct pump * pump = (struct pump *) ds->target;
	struct controller_workspace * c_ws = (struct controller_workspace *) pump->ws->specific;
	struct config * config = (struct config *) pump->config;
	float * water_flow = (float *) &pump->specific;
	//pdebug("getting data specific to %s...\n", pump->name);
	get_water_flow_ds(c_ws, config->rio_water_flow_fb_unit, config->rio_water_flow_fb_slot, config->rio_water_flow_fb_channel, config->rio_water_flow_fb_max_flow, config->rio_water_flow_fb_min_flow, config->rio_water_flow_fb_max_voltage, config->rio_water_flow_fb_min_voltage, water_flow);
}

static int specific_build_status(struct pump * pump, char ** status, int * alloced, int curr_pos) {
	float * water_flow = (float *) &pump->specific;
	curr_pos = write_status_datum(status, alloced, water_flow, sizeof(*water_flow), curr_pos, false);
	return curr_pos;
}

static int specific_parse_status(struct pump * pump, char * status, int alloced, int curr_pos) {
	float * water_flow = (float *) &pump->specific;
	curr_pos = read_status_datum(status, alloced, (void *) water_flow, sizeof(*water_flow), curr_pos, false);
	return curr_pos;
}

static void specific_dump_ws(struct pump * pump) {
	float * water_flow = (float *) &pump->specific;
	pdebug("%-5s  ->water_flow=%.3e\n", pump->name, *water_flow);
}

// Init

void init_cryo_compressor_pump(struct pump * pump) {
	// Callback assignment
	pump->specific_build_status = &specific_build_status;
	pump->specific_parse_status = &specific_parse_status;
	pump->specific_dump_ws = &specific_dump_ws;
	pump->start_pump = &start_pump;
	pump->stop_pump = &stop_pump;
	pump->get_ds_running = &get_ds_running;
	pump->get_ds_specific = &get_ds_specific;
}

// Config

void config_cryo_compressor_pump(struct pump * pump) {
	struct config_workspace * global_config = pump->ws->config;
	struct config * config = (struct config *) malloc(sizeof(struct config));

	// Config
	pump->config = (void *) config;
	config->rio_run_unit = get_int_value_config(global_config, "rio_run_cryo_compressor_unit");
	config->rio_run_slot = get_int_value_config(global_config, "rio_run_cryo_compressor_slot");
	config->rio_run_channel = get_int_value_config(global_config, "rio_run_cryo_compressor_channel");
	config->rio_water_flow_fb_unit = get_int_value_config(global_config, "rio_water_flow_cryo_compressor_fb_unit");
	config->rio_water_flow_fb_slot = get_int_value_config(global_config, "rio_water_flow_cryo_compressor_fb_slot");
	config->rio_water_flow_fb_channel = get_int_value_config(global_config, "rio_water_flow_cryo_compressor_fb_channel");
	config->rio_water_flow_fb_max_flow = get_float_value_config(global_config, "rio_water_flow_cryo_compressor_fb_max_flow");
	config->rio_water_flow_fb_min_flow = get_float_value_config(global_config, "rio_water_flow_cryo_compressor_fb_min_flow");
	config->rio_water_flow_fb_max_voltage = get_float_value_config(global_config, "rio_water_flow_cryo_compressor_fb_max_voltage");
	config->rio_water_flow_fb_min_voltage = get_float_value_config(global_config, "rio_water_flow_cryo_compressor_fb_min_voltage");
}
