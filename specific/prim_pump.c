/*
 * Copyright (c) 2021-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "../controller/controller.h"
#include "components.h"
#include "data_sources.h"

struct config {
	int p_rs485_unit;
	int valve_in;
	int rio_run_unit;
	int rio_run_slot;
	int rio_run_channel;
	int rio_run_fb_unit;
	int rio_run_fb_slot;
	int rio_run_fb_channel;
	int rio_warning_fb_unit;
	int rio_warning_fb_slot;
	int rio_warning_fb_channel;
	int rio_hazard_fb_unit;
	int rio_hazard_fb_slot;
	int rio_hazard_fb_channel;
	int rio_valve_inlet_fb_unit;
	int rio_valve_inlet_fb_slot;
	int rio_valve_inlet_opened_fb_channel;
	int rio_valve_inlet_closed_fb_channel;
	int rio_water_flow_fb_unit;
	int rio_water_flow_fb_slot;
	int rio_water_flow_fb_channel;
	float rio_water_flow_fb_max_flow;
	float rio_water_flow_fb_min_flow;
	float rio_water_flow_fb_max_voltage;
	float rio_water_flow_fb_min_voltage;
	int p_addr;
};


// Valves

static void open_inlet_valve(void * target, char * param __attribute__((unused))) {
	struct pump * pump = (struct pump *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) pump->ws->specific;
	struct config * config = (struct config *) pump->config;
	pdebug("opening primary pump %s inlet valve...\n", pump->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_in, true);
}

static void close_inlet_valve(void * target, char * param __attribute__((unused))) {
	struct pump * pump = (struct pump *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) pump->ws->specific;
	struct config * config = (struct config *) pump->config;
	pdebug("closing primary pump %s inlet valve...\n", pump->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_in, false);
}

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

static void get_ds_p(struct data_source * ds) {
	struct config * config = (struct config *) ((struct pump *) ds->target)->config;
	//pdebug("getting data from pirani gauge of primary pump...\n");
	get_p_pfeiffer_ds(ds, config->p_addr);
}

static void get_ds_inlet_v(struct data_source * ds) {
	struct config * config = (struct config *) ((struct pump *) ds->target)->config;
	//pdebug("getting data from inlet valve of primary pump...\n");
	get_valve_status_rio_air_ds(ds, config->valve_in, 0, config->rio_valve_inlet_fb_unit, config->rio_valve_inlet_fb_slot, config->rio_valve_inlet_opened_fb_channel, config->rio_valve_inlet_closed_fb_channel);
}

static void get_ds_running(struct data_source * ds) {
	struct config * config = (struct config *) ((struct pump *) ds->target)->config;
	//pdebug("getting data from primary pump...\n");
	get_datum_rio_ds(ds, config->rio_run_fb_unit, config->rio_run_fb_slot, config->rio_run_fb_channel);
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

void init_prim_pump(struct pump * pump) {
	// Callback assignment
	pump->specific_build_status = &specific_build_status;
	pump->specific_parse_status = &specific_parse_status;
	pump->specific_dump_ws = &specific_dump_ws;
	pump->start_pump = &start_pump;
	pump->stop_pump = &stop_pump;
	pump->get_ds_p = &get_ds_p;
	pump->get_ds_running = &get_ds_running;
	pump->get_ds_inlet_v = &get_ds_inlet_v;
	pump->open_inlet_pump = &open_inlet_valve;
	pump->close_inlet_pump = &close_inlet_valve;
	pump->get_ds_specific = &get_ds_specific;
}

// Config

void config_prim_pump(struct pump * pump) {
	struct config_workspace * global_config = pump->ws->config;
	struct config * config = (struct config *) malloc(sizeof(struct config));

	// Config
	pump->config = (void *) config;
	config->p_rs485_unit = get_int_value_config(global_config, "p_rs485_unit");
	config->valve_in = get_int_value_config(global_config, "valve_prim_global");
	config->rio_run_unit = get_int_value_config(global_config, "rio_run_prim_global_unit");
	config->rio_run_slot = get_int_value_config(global_config, "rio_run_prim_global_slot");
	config->rio_run_channel = get_int_value_config(global_config, "rio_run_prim_global_channel");
	config->rio_run_fb_unit = get_int_value_config(global_config, "rio_run_prim_global_fb_unit");
	config->rio_run_fb_slot = get_int_value_config(global_config, "rio_run_prim_global_fb_slot");
	config->rio_run_fb_channel = get_int_value_config(global_config, "rio_run_prim_global_fb_channel");
	config->rio_warning_fb_unit = get_int_value_config(global_config, "rio_warning_prim_global_fb_unit");
	config->rio_warning_fb_slot = get_int_value_config(global_config, "rio_warning_prim_global_fb_slot");
	config->rio_warning_fb_channel = get_int_value_config(global_config, "rio_warning_prim_global_fb_channel");
	config->rio_hazard_fb_unit = get_int_value_config(global_config, "rio_hazard_prim_global_fb_unit");
	config->rio_hazard_fb_slot = get_int_value_config(global_config, "rio_hazard_prim_global_fb_slot");
	config->rio_hazard_fb_channel = get_int_value_config(global_config, "rio_hazard_prim_global_fb_channel");
	config->rio_valve_inlet_fb_unit = get_int_value_config(global_config, "rio_valve_prim_global_fb_unit");
	config->rio_valve_inlet_fb_slot = get_int_value_config(global_config, "rio_valve_prim_global_fb_slot");
	config->rio_valve_inlet_opened_fb_channel = get_int_value_config(global_config, "rio_valve_prim_global_opened_fb_channel");
	config->rio_valve_inlet_closed_fb_channel = get_int_value_config(global_config, "rio_valve_prim_global_closed_fb_channel");
	config->p_addr = get_int_value_config(global_config, "p_prim_global_rs485_addr");
	config->rio_water_flow_fb_unit = get_int_value_config(global_config, "rio_water_flow_primary_pump_fb_unit");
	config->rio_water_flow_fb_slot = get_int_value_config(global_config, "rio_water_flow_primary_pump_fb_slot");
	config->rio_water_flow_fb_channel = get_int_value_config(global_config, "rio_water_flow_primary_pump_fb_channel");
	config->rio_water_flow_fb_max_flow = get_float_value_config(global_config, "rio_water_flow_primary_pump_fb_max_flow");
	config->rio_water_flow_fb_min_flow = get_float_value_config(global_config, "rio_water_flow_primary_pump_fb_min_flow");
	config->rio_water_flow_fb_max_voltage = get_float_value_config(global_config, "rio_water_flow_primary_pump_fb_max_voltage");
	config->rio_water_flow_fb_min_voltage = get_float_value_config(global_config, "rio_water_flow_primary_pump_fb_min_voltage");
}
