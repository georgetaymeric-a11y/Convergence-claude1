/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "../controller/controller.h"
#include "components.h"
#include "data_sources.h"

struct config {
	int p_rs485_unit;
	int valve_prim;
	uint8_t rio_valve_prim_fb_unit;
	uint8_t rio_valve_prim_fb_slot;
	uint8_t rio_valve_prim_opened_fb_channel;
	uint8_t rio_valve_prim_closed_fb_channel;
	int valve_vent;
	int valve_cryo;
	uint8_t rio_valve_cryo_fb_unit;
	uint8_t rio_valve_cryo_fb_slot;
	uint8_t rio_valve_cryo_opened_fb_channel;
	uint8_t rio_valve_cryo_closed_fb_channel;
	int valve_cryo_vent;
	int valve_cryo_to_prim;
	uint8_t rio_valve_cryo_to_prim_fb_unit;
	uint8_t rio_valve_cryo_to_prim_fb_slot;
	uint8_t rio_valve_cryo_to_prim_opened_fb_channel;
	uint8_t rio_valve_cryo_to_prim_closed_fb_channel;
	int valve_sputt_robot_open;
	int valve_sputt_robot_close;
	uint8_t rio_valve_sputt_robot_fb_unit;
	uint8_t rio_valve_sputt_robot_fb_slot;
	uint8_t rio_valve_sputt_robot_opened_fb_channel;
	uint8_t rio_valve_sputt_robot_closed_fb_channel;
	int valve_ll_robot_open;
	int valve_ll_robot_close;
	uint8_t rio_valve_ll_robot_fb_unit;
	uint8_t rio_valve_ll_robot_fb_slot;
	uint8_t rio_valve_ll_robot_opened_fb_channel;
	uint8_t rio_valve_ll_robot_closed_fb_channel;
	uint8_t rio_run_unit;
	uint8_t rio_run_slot;
	uint8_t rio_run_channel;
	int p_addr;
	int p_cryo_addr;
	int cryotemp_channel;
};

// Valves

static void open_to_prim_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	if (!ban_open_to_prim_v(chamber) || SKIP_BANS) {
		pdebug("opening primary valve of %s...\n", chamber->name);
		act_valve_airdist(c_ws->airdist_ws, config->valve_prim, true);
	}
}

static void close_to_prim_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	pdebug("closing primary valve of %s...\n", chamber->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_prim, false);
}

static void open_to_cryo_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	if (!ban_open_to_cryo_v(chamber) || SKIP_BANS) {
		pdebug("opening cryo valve of %s...\n", chamber->name);
		act_valve_airdist(c_ws->airdist_ws, config->valve_cryo, true);
	}
}

static void close_to_cryo_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	pdebug("closing cryo valve of %s...\n", chamber->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_cryo, false);
}

static void open_vent_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	if (!ban_open_vent_v(chamber) || SKIP_BANS) {
		pdebug("opening vent valve of %s...\n", chamber->name);
		act_valve_airdist(c_ws->airdist_ws, config->valve_vent, true);
	}
}

static void close_vent_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	pdebug("closing vent valve of %s...\n", chamber->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_vent, false);
}

static void open_cryo_to_prim_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	if (!ban_open_cryo_to_prim_v(chamber) || SKIP_BANS) {
		pdebug("opening primary valve of cryo %s...\n", chamber->name);
		act_valve_airdist(c_ws->airdist_ws, config->valve_cryo_to_prim, true);
	}
}

static void close_cryo_to_prim_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	pdebug("closing primary valve of cryo %s...\n", chamber->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_cryo_to_prim, false);
}

static void open_cryo_vent_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	if (!ban_open_cryo_vent_v(chamber) || SKIP_BANS) {
		pdebug("opening vent valve of cryo %s...\n", chamber->name);
		act_valve_airdist(c_ws->airdist_ws, config->valve_cryo_vent, true);
	}
}

static void close_cryo_vent_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	pdebug("closing vent valve of cryo %s...\n", chamber->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_cryo_vent, false);
}

// Cryo

static void start_cryo(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct config * config = (struct config *) chamber->config;
	if (!ban_start_cryo(chamber) || SKIP_BANS) {
		run_component(chamber->ws->specific, config->rio_run_unit, config->rio_run_slot, config->rio_run_channel, "cryo pump", chamber->name, true);
	}
}

static void stop_cryo(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct config * config = (struct config *) chamber->config;
	if (!ban_stop_cryo(chamber) || SKIP_BANS) {
		run_component(chamber->ws->specific, config->rio_run_unit, config->rio_run_slot, config->rio_run_channel, "cryo pump", chamber->name, false);
	}
}

// Data sources

static void get_ds_fr_p(struct data_source * ds) {
	struct config * config = (struct config *) ((struct chamber *) ds->target)->config;
	//pdebug("getting data from full range gauge of %s...\n", ((struct chamber *) ds->target)->name);
	get_p_pfeiffer_ds(ds, config->p_addr);
}

static void get_ds_cryo_pi_p(struct data_source * ds) {
	struct config * config = (struct config *) ((struct chamber *) ds->target)->config;
	//pdebug("getting data from pirani gauge of %s cryo...\n", ((struct chamber *) ds->target)->name);
	get_p_pfeiffer_ds(ds, config->p_cryo_addr);
}

static void get_ds_prim_v(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	struct config * config = (struct config *) chamber->config;
	//pdebug("getting data from primary valve %s...\n", chamber->name);
	get_valve_status_rio_air_ds(ds, config->valve_prim, 0, config->rio_valve_prim_fb_unit, config->rio_valve_prim_fb_slot, config->rio_valve_prim_opened_fb_channel, config->rio_valve_prim_closed_fb_channel);
}

static void get_ds_cryo_v(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	struct config * config = (struct config *) chamber->config;
	//pdebug("getting data from cryo valve %s...\n", chamber->name);
	get_valve_status_rio_air_ds(ds, config->valve_cryo, 0, config->rio_valve_cryo_fb_unit, config->rio_valve_cryo_fb_slot, config->rio_valve_cryo_opened_fb_channel, config->rio_valve_cryo_closed_fb_channel);
}

static void get_ds_vent_v(struct data_source * ds) {
	struct config * config = (struct config *) ((struct chamber *) ds->target)->config;
	//pdebug("getting data from vent valve %s...\n", ((struct chamber *) ds->target)->name);
	get_valve_status_air_ds(ds, config->valve_vent);
}

static void get_ds_cryo_to_prim_v(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	struct config * config = (struct config *) chamber->config;
	//pdebug("getting data from cryo to primary valve %s...\n", chamber->name);
	get_valve_status_rio_air_ds(ds, config->valve_cryo_to_prim, 0, config->rio_valve_cryo_to_prim_fb_unit, config->rio_valve_cryo_to_prim_fb_slot, config->rio_valve_cryo_to_prim_opened_fb_channel, config->rio_valve_cryo_to_prim_closed_fb_channel);
}

static void get_ds_cryo_vent_v(struct data_source * ds) {
	struct config * config = (struct config *) ((struct chamber *) ds->target)->config;
	//pdebug("getting data from cryo vent valve %s...\n", ((struct chamber *) ds->target)->name);
	get_valve_status_air_ds(ds, config->valve_cryo_vent);
}

static void get_ds_cryo_temp(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	struct config * config = (struct config *) chamber->config;
	//pdebug("getting cryo temp on %s...\n", chamber->name);
	get_datum_cryotemp_ds(ds, config->cryotemp_channel);
}

static void get_ds_running_cryo(struct data_source * ds) {
	struct config * config = (struct config *) ((struct chamber *) ds->target)->config;
	//pdebug("getting data from cryo running state %s...\n", chamber->name);
	get_datum_rio_ds(ds, config->rio_run_unit, config->rio_run_slot, config->rio_run_channel);
}

// Transfer valves

static void open_valve_ll(void * target, char * param __attribute__((unused))) {
	struct chamber_link * chamber_link = (struct chamber_link *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber_link->chamber0->ws->specific;
	struct config * config = (struct config *) chamber_link->chamber1->config;
	if (!ban_open_transfer_v(chamber_link->chamber0, chamber_link->chamber1) || SKIP_BANS) {
		chamber_link->closed_valve = false; //TODO: replace by reading rio
		pdebug("opening valve between ll and robot\n");
		act_valve_airdist(c_ws->airdist_ws, config->valve_ll_robot_close, false);
		act_valve_airdist(c_ws->airdist_ws, config->valve_ll_robot_open, true);
	}
}

static void close_valve_ll(void * target, char * param __attribute__((unused))) {
	struct chamber_link * chamber_link = (struct chamber_link *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber_link->chamber1->ws->specific;
	struct config * config = (struct config *) chamber_link->chamber1->config;
	chamber_link->closed_valve = true; //TODO: replace by reading rio
	pdebug("closing valve between ll and robot\n");
	act_valve_airdist(c_ws->airdist_ws, config->valve_ll_robot_open, false);
	act_valve_airdist(c_ws->airdist_ws, config->valve_ll_robot_close, true);
}

static void open_valve_sputt(void * target, char * param __attribute__((unused))) {
	struct chamber_link * chamber_link = (struct chamber_link *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber_link->chamber0->ws->specific;
	struct config * config = (struct config *) chamber_link->chamber1->config;
	if (!ban_open_transfer_v(chamber_link->chamber0, chamber_link->chamber1) || SKIP_BANS) {
		chamber_link->closed_valve = false; //TODO: replace by reading rio
		pdebug("opening valve between sputt and robot\n");
		act_valve_airdist(c_ws->airdist_ws, config->valve_sputt_robot_close, false);
		act_valve_airdist(c_ws->airdist_ws, config->valve_sputt_robot_open, true);
	}
}

static void close_valve_sputt(void * target, char * param __attribute__((unused))) {
	struct chamber_link * chamber_link = (struct chamber_link *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber_link->chamber1->ws->specific;
	struct config * config = (struct config *) chamber_link->chamber1->config;
	pdebug("closing valve between sputt and robot\n");
	act_valve_airdist(c_ws->airdist_ws, config->valve_sputt_robot_open, false);
	act_valve_airdist(c_ws->airdist_ws, config->valve_sputt_robot_close, true);
}

static void get_ds_trans_valve_ll(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	struct config * config = (struct config *) chamber->config;
	//pdebug("getting data from transfer valve ll %s...\n", chamber->name);
	get_valve_status_rio_air_ds(ds, config->valve_ll_robot_open, config->valve_ll_robot_close, config->rio_valve_ll_robot_fb_unit, config->rio_valve_ll_robot_fb_slot, config->rio_valve_ll_robot_opened_fb_channel, config->rio_valve_ll_robot_closed_fb_channel);
}

static void get_ds_trans_valve_sputt(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	struct config * config = (struct config *) chamber->config;
	//pdebug("getting data from transfer valve sputt %s...\n", chamber->name);
	get_valve_status_rio_air_ds(ds, config->valve_sputt_robot_open, config->valve_sputt_robot_close, config->rio_valve_sputt_robot_fb_unit, config->rio_valve_sputt_robot_fb_slot, config->rio_valve_sputt_robot_opened_fb_channel, config->rio_valve_sputt_robot_closed_fb_channel);
}

// Init

void init_robot_chamber(struct chamber * chamber) {
	// Callback assignment
	chamber->open_to_prim_v = &open_to_prim_v;
	chamber->close_to_prim_v = &close_to_prim_v;
	chamber->open_to_cryo_v = &open_to_cryo_v;
	chamber->close_to_cryo_v = &close_to_cryo_v;
	chamber->open_vent_v = &open_vent_v;
	chamber->close_vent_v = &close_vent_v;
	chamber->open_cryo_to_prim_v = &open_cryo_to_prim_v;
	chamber->close_cryo_to_prim_v = &close_cryo_to_prim_v;
	chamber->open_cryo_vent_v = &open_cryo_vent_v;
	chamber->close_cryo_vent_v = &close_cryo_vent_v;
	chamber->start_cryo = &start_cryo;
	chamber->stop_cryo = &stop_cryo;
	chamber->get_ds_fr_p = &get_ds_fr_p;
	chamber->get_ds_cryo_pi_p = &get_ds_cryo_pi_p;
	chamber->get_ds_prim_v = &get_ds_prim_v;
	chamber->get_ds_cryo_v = &get_ds_cryo_v;
	chamber->get_ds_vent_v = &get_ds_vent_v;
	chamber->get_ds_cryo_to_prim_v = &get_ds_cryo_to_prim_v;
	chamber->get_ds_cryo_vent_v = &get_ds_cryo_vent_v;
	chamber->get_ds_cryo_temp = &get_ds_cryo_temp;
	chamber->get_ds_running_cryo = &get_ds_running_cryo;
	chamber->links[0]->open_valve = open_valve_ll;
	chamber->links[0]->close_valve = close_valve_ll;
	chamber->links[0]->get_ds_trans_valve = get_ds_trans_valve_ll;
	chamber->links[1]->open_valve = open_valve_sputt;
	chamber->links[1]->close_valve = close_valve_sputt;
	chamber->links[1]->get_ds_trans_valve = get_ds_trans_valve_sputt;
}

// Config

void config_robot_chamber(struct chamber * chamber) {
	int j;
	struct config_workspace * global_config = chamber->ws->config;
	struct config * config = (struct config *) malloc(sizeof(struct config));

	// Config
	chamber->config = (void *) config;
	config->p_rs485_unit = get_int_value_config(global_config, "p_rs485_unit");
	config->valve_prim = get_int_value_config(global_config, "valve_prim_robot");
	config->valve_vent = get_int_value_config(global_config, "valve_vent_robot");
	config->valve_cryo = get_int_value_config(global_config, "valve_cryo_robot");
	config->valve_cryo_vent = get_int_value_config(global_config, "valve_cryo_vent_robot");
	config->valve_cryo_to_prim = get_int_value_config(global_config, "valve_cryo_to_prim_robot");
	config->valve_sputt_robot_open = get_int_value_config(global_config, "valve_sputt_robot_open");
	config->valve_sputt_robot_close = get_int_value_config(global_config, "valve_sputt_robot_close");
	config->valve_ll_robot_open = get_int_value_config(global_config, "valve_ll_robot_open");
	config->valve_ll_robot_close = get_int_value_config(global_config, "valve_ll_robot_close");
	config->rio_valve_prim_fb_unit = get_int_value_config(global_config, "rio_valve_prim_robot_fb_unit");
	config->rio_valve_prim_fb_slot = get_int_value_config(global_config, "rio_valve_prim_robot_fb_slot");
	config->rio_valve_prim_opened_fb_channel = get_int_value_config(global_config, "rio_valve_prim_robot_opened_fb_channel");
	config->rio_valve_prim_closed_fb_channel = get_int_value_config(global_config, "rio_valve_prim_robot_closed_fb_channel");
	config->rio_valve_cryo_fb_unit = get_int_value_config(global_config, "rio_valve_cryo_robot_fb_unit");
	config->rio_valve_cryo_fb_slot = get_int_value_config(global_config, "rio_valve_cryo_robot_fb_slot");
	config->rio_valve_cryo_opened_fb_channel = get_int_value_config(global_config, "rio_valve_cryo_robot_opened_fb_channel");
	config->rio_valve_cryo_closed_fb_channel = get_int_value_config(global_config, "rio_valve_cryo_robot_closed_fb_channel");
	config->rio_valve_cryo_to_prim_fb_unit = get_int_value_config(global_config, "rio_valve_cryo_to_prim_robot_fb_unit");
	config->rio_valve_cryo_to_prim_fb_slot = get_int_value_config(global_config, "rio_valve_cryo_to_prim_robot_fb_slot");
	config->rio_valve_cryo_to_prim_opened_fb_channel = get_int_value_config(global_config, "rio_valve_cryo_to_prim_robot_opened_fb_channel");
	config->rio_valve_cryo_to_prim_closed_fb_channel = get_int_value_config(global_config, "rio_valve_cryo_to_prim_robot_closed_fb_channel");
	config->rio_valve_sputt_robot_fb_unit = get_int_value_config(global_config, "rio_valve_sputt_robot_fb_unit");
	config->rio_valve_sputt_robot_fb_slot = get_int_value_config(global_config, "rio_valve_sputt_robot_fb_slot");
	config->rio_valve_sputt_robot_opened_fb_channel = get_int_value_config(global_config, "rio_valve_sputt_robot_opened_fb_channel");
	config->rio_valve_sputt_robot_closed_fb_channel = get_int_value_config(global_config, "rio_valve_sputt_robot_closed_fb_channel");
	config->rio_valve_ll_robot_fb_unit = get_int_value_config(global_config, "rio_valve_ll_robot_fb_unit");
	config->rio_valve_ll_robot_fb_slot = get_int_value_config(global_config, "rio_valve_ll_robot_fb_slot");
	config->rio_valve_ll_robot_opened_fb_channel = get_int_value_config(global_config, "rio_valve_ll_robot_opened_fb_channel");
	config->rio_valve_ll_robot_closed_fb_channel = get_int_value_config(global_config, "rio_valve_ll_robot_closed_fb_channel");
	config->rio_run_unit = get_int_value_config(global_config, "rio_run_cryo_robot_unit");
	config->rio_run_slot = get_int_value_config(global_config, "rio_run_cryo_robot_slot");
	config->rio_run_channel = get_int_value_config(global_config, "rio_run_cryo_robot_channel");

	config->p_addr = get_int_value_config(global_config, "p_robot_rs485_addr");
	config->p_cryo_addr = get_int_value_config(global_config, "p_cryo_robot_rs485_addr");
	config->cryotemp_channel = get_int_value_config(global_config, "cryotemp_channel_robot");

	//TODO: get from conf file
	chamber->closed_cryo_to_prim_v_on = true;
	chamber->closed_cryo_vent_v_on = true;
	chamber->closed_to_prim_v_on = true;
	chamber->closed_to_cryo_v_on = true;
	chamber->closed_vent_v_on = true;
	chamber->cryo_temp_on = true;
	chamber->fr_p_on = true;
	chamber->cryo_pi_p_on = true;
	for (j=0; j<chamber->num_links; j++) {
		chamber->links[j]->closed_valve_on = true;
	}
}
