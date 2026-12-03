/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "../controller/controller.h"
#include "components.h"
#include "data_sources.h"
#include "specific_chambers.h"

struct config {
	int p_rs485_unit;
	int valve_cryo_sputt_rs485_addr;
	int valve_prim;
	uint8_t rio_valve_prim_fb_unit;
	uint8_t rio_valve_prim_fb_slot;
	uint8_t rio_valve_prim_opened_fb_channel;
	uint8_t rio_valve_prim_closed_fb_channel;
	int valve_vent;
	int valve_cryo_vent;
	int valve_cryo_to_prim;
	int valve_N2;
	int valve_Ar;
	int valve_O2;
	uint8_t rio_valve_cryo_to_prim_fb_unit;
	uint8_t rio_valve_cryo_to_prim_fb_slot;
	uint8_t rio_valve_cryo_to_prim_opened_fb_channel;
	uint8_t rio_valve_cryo_to_prim_closed_fb_channel;
	uint8_t rio_run_unit;
	uint8_t rio_run_slot;
	uint8_t rio_run_channel;
	int valve_sputt_robot_open;
	int valve_sputt_robot_close;
	int p_addr;
	int p_cryo_addr;
	int cryotemp_channel;
	uint8_t valve_water_cold;
	uint8_t valve_water_hot;
	int rio_water_flow_plasma_sources_fb_unit;
	int rio_water_flow_plasma_sources_fb_slot;
	int rio_water_flow_plasma_sources_fb_channel;
	float rio_water_flow_plasma_sources_fb_max_flow;
	float rio_water_flow_plasma_sources_fb_min_flow;
	float rio_water_flow_plasma_sources_fb_max_voltage;
	float rio_water_flow_plasma_sources_fb_min_voltage;
};

enum gas {N2, Ar, O2};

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
	struct config * config = (struct config *) chamber->config;
	struct vat_workspace * vat_ws = ((struct controller_workspace *) chamber->ws->specific)->vat_ws;
	if (!ban_open_to_cryo_v(chamber) || SKIP_BANS) {
		pdebug("opening cryo valve of %s...\n", chamber->name);
		act_valve_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, true);
	}
}

static void close_to_cryo_v(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct config * config = (struct config *) chamber->config;
	struct vat_workspace * vat_ws = ((struct controller_workspace *) chamber->ws->specific)->vat_ws;
	pdebug("closing cryo valve of %s...\n", chamber->name);
	act_valve_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, false);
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

void valve_process_gas(void * target, enum gas gas, bool state) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	int valve;
	switch (gas) {
	case N2: valve = config->valve_N2; break;
	case Ar: valve = config->valve_Ar; break;
	case O2: valve = config->valve_O2; break;
	default: pdebug("invalid gas code %d\n", gas); return;
	}
	pdebug("%s %s valve of %s...\n", state?"opening":"closing", gas==N2?"N2":gas==Ar?"Ar":"O2", chamber->name);
	act_valve_airdist(c_ws->airdist_ws, valve, state);
}

static void open_N2_v(void * target, char * param __attribute__((unused))) {
	valve_process_gas(target, N2, true);
}

static void close_N2_v(void * target, char * param __attribute__((unused))) {
	valve_process_gas(target, N2, false);
}

static void open_Ar_v(void * target, char * param __attribute__((unused))) {
	valve_process_gas(target, Ar, true);
}

static void close_Ar_v(void * target, char * param __attribute__((unused))) {
	valve_process_gas(target, Ar, false);
}
static void open_O2_v(void * target, char * param __attribute__((unused))) {
	valve_process_gas(target, O2, true);
}

static void close_O2_v(void * target, char * param __attribute__((unused))) {
	valve_process_gas(target, O2, false);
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

// Gases
/*
static void open_gas1_v(void * target, char * param) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	chamber->closed_gas1_v = false; //TODO: replace by reading rio
	pdebug("opening gas1 (%s) valve on %s...\n", chamber->gas[0]->name, chamber->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_gas1_sputt, true);
	}
}

static void close_cryo_vent_v(void * target, char * param) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	chamber->closed_gas1_v = true; //TODO: replace by reading rio
	pdebug("closing gas1 (%s) valve on %s...\n", chamber->gas[0]->name, chamber->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_gas1_sputt, false);
}
*/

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
	struct vat_workspace * vat_ws = ((struct controller_workspace *) chamber->ws->specific)->vat_ws;
	//pdebug("getting data from cryo valve %s...\n", chamber->name);
	uint8_t status;
	uint8_t * valve = ds->data_target;
	get_status_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, &status);
	switch (status) {
		case 0:  *valve = 1; break; // 0 means intermediate, so this could actually be 1 (offing) or 2 (oning)
		case 1:  *valve = 3; break;
		case 2:  *valve = 0; break;
		default: pdebug("error getting vat valve status\n");
	}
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

static void get_ds_specific(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct sputt_workspace * specific = (struct sputt_workspace *) chamber->specific;
	struct config * config = (struct config *) chamber->config;
	struct vat_workspace * vat_ws = ((struct controller_workspace *) chamber->ws->specific)->vat_ws;
	struct airdist_workspace * airdist_ws = ((struct controller_workspace *) chamber->ws->specific)->airdist_ws;
	//pdebug("getting data specific to %s...\n", chamber->name);
	get_p_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, &specific->vat_p);
	get_aperture_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, &specific->vat_aperture);
	get_target_p_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, &specific->vat_target_p);
	get_target_aperture_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, &specific->vat_target_aperture);
	get_valve_status_airdist(airdist_ws, config->valve_N2, &specific->N2_v);
	get_valve_status_airdist(airdist_ws, config->valve_Ar, &specific->Ar_v);
	get_valve_status_airdist(airdist_ws, config->valve_O2, &specific->O2_v);
	get_water_flow_ds(c_ws, config->rio_water_flow_plasma_sources_fb_unit, config->rio_water_flow_plasma_sources_fb_slot, config->rio_water_flow_plasma_sources_fb_channel, config->rio_water_flow_plasma_sources_fb_max_flow, config->rio_water_flow_plasma_sources_fb_min_flow, config->rio_water_flow_plasma_sources_fb_max_voltage, config->rio_water_flow_plasma_sources_fb_min_voltage, &specific->water_flow_plasma_sources);
}

static int specific_build_status(struct chamber * chamber, char ** status, int * alloced, int curr_pos) {
	struct sputt_workspace * specific = (struct sputt_workspace *) chamber->specific;
	curr_pos = write_status_datum(status, alloced, &specific->vat_p, sizeof(specific->vat_p), curr_pos, false);
	curr_pos = write_status_datum(status, alloced, &specific->vat_aperture, sizeof(specific->vat_aperture), curr_pos, false);
	curr_pos = write_status_datum(status, alloced, &specific->vat_target_p, sizeof(specific->vat_target_p), curr_pos, false);
	curr_pos = write_status_datum(status, alloced, &specific->vat_target_aperture, sizeof(specific->vat_target_aperture), curr_pos, false);
	curr_pos = write_status_datum(status, alloced, &specific->N2_v, sizeof(specific->N2_v), curr_pos, false);
	curr_pos = write_status_datum(status, alloced, &specific->Ar_v, sizeof(specific->Ar_v), curr_pos, false);
	curr_pos = write_status_datum(status, alloced, &specific->O2_v, sizeof(specific->O2_v), curr_pos, false);
	curr_pos = write_status_datum(status, alloced, &specific->water_flow_plasma_sources, sizeof(specific->water_flow_plasma_sources), curr_pos, false);
	return curr_pos;
}

static int specific_parse_status(struct chamber * chamber, char * status, int alloced, int curr_pos) {
	struct sputt_workspace * specific = (struct sputt_workspace *) chamber->specific;
	curr_pos = read_status_datum(status, alloced, (void *) &specific->vat_p, sizeof(specific->vat_p), curr_pos, false);
	curr_pos = read_status_datum(status, alloced, (void *) &specific->vat_aperture, sizeof(specific->vat_aperture), curr_pos, false);
	curr_pos = read_status_datum(status, alloced, (void *) &specific->vat_target_p, sizeof(specific->vat_target_p), curr_pos, false);
	curr_pos = read_status_datum(status, alloced, (void *) &specific->vat_target_aperture, sizeof(specific->vat_target_aperture), curr_pos, false);
	curr_pos = read_status_datum(status, alloced, (void *) &specific->N2_v, sizeof(specific->N2_v), curr_pos, false);
	curr_pos = read_status_datum(status, alloced, (void *) &specific->Ar_v, sizeof(specific->Ar_v), curr_pos, false);
	curr_pos = read_status_datum(status, alloced, (void *) &specific->O2_v, sizeof(specific->O2_v), curr_pos, false);
	curr_pos = read_status_datum(status, alloced, (void *) &specific->water_flow_plasma_sources, sizeof(specific->water_flow_plasma_sources), curr_pos, false);
	return curr_pos;
}

static void specific_dump_ws(struct chamber * chamber) {
	struct sputt_workspace * specific = (struct sputt_workspace *) chamber->specific;
	pdebug("%-5s  ->vat_p=%.3e\n", chamber->name, specific->vat_p);
	pdebug("%-5s  ->vat_aperture=%.3e\n", chamber->name, specific->vat_aperture);
	pdebug("%-5s  ->vat_target_p=%.3e\n", chamber->name, specific->vat_target_p);
	pdebug("%-5s  ->vat_target_aperture=%.3e\n", chamber->name, specific->vat_target_aperture);
	pdebug("%-5s  ->N2_v=%d\n", chamber->name, specific->N2_v);
	pdebug("%-5s  ->Ar_v=%d\n", chamber->name, specific->Ar_v);
	pdebug("%-5s  ->O2_v=%d\n", chamber->name, specific->O2_v);
	pdebug("%-5s  ->water_flow_plasma_sources=%.3e\n", chamber->name, specific->water_flow_plasma_sources);
}

static void zero_p(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct config * config = (struct config *) chamber->config;
	struct vat_workspace * vat_ws = ((struct controller_workspace *) chamber->ws->specific)->vat_ws;
	pdebug("zeroing of vat sensor on %s\n", chamber->name);
	zero_sensor_vat(vat_ws, config->valve_cryo_sputt_rs485_addr);
}

static void set_target_p(void * target, char * param) {
	struct chamber * chamber = (struct chamber *) target;
	struct config * config = (struct config *) chamber->config;
	struct vat_workspace * vat_ws = ((struct controller_workspace *) chamber->ws->specific)->vat_ws;
	float p;
	pdebug("setting target_p of vat on %s to %s\n", chamber->name, param);
	p = strtof(param, NULL);
	set_target_p_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, p);
}

static void set_target_aperture(void * target, char * param) {
	struct chamber * chamber = (struct chamber *) target;
	struct config * config = (struct config *) chamber->config;
	struct vat_workspace * vat_ws = ((struct controller_workspace *) chamber->ws->specific)->vat_ws;
	float aperture;
	pdebug("setting target_aperture of vat on %s to %s\n", chamber->name, param);
	aperture = strtof(param, NULL);
	set_target_aperture_vat(vat_ws, config->valve_cryo_sputt_rs485_addr, aperture);
}

static void learn(void * target, char * param __attribute__((unused))) {
	struct chamber * chamber = (struct chamber *) target;
	struct config * config = (struct config *) chamber->config;
	struct vat_workspace * vat_ws = ((struct controller_workspace *) chamber->ws->specific)->vat_ws;
	pdebug("learning vat on %s\n", chamber->name);
	learn_vat(vat_ws, config->valve_cryo_sputt_rs485_addr);
}

void water_valve(void * target, bool state) {
	struct chamber * chamber = (struct chamber *) target;
	struct controller_workspace * c_ws = (struct controller_workspace *) chamber->ws->specific;
	struct config * config = (struct config *) chamber->config;
	pdebug("%s water valve of %s...\n", state?"opening":"closing", chamber->name);
	act_valve_airdist(c_ws->airdist_ws, config->valve_water_hot, state);
	act_valve_airdist(c_ws->airdist_ws, config->valve_water_cold, state);
}

static void open_water_v(void * target, char * param __attribute__((unused))) {
	water_valve(target, true);
}

static void close_water_v(void * target, char * param __attribute__((unused))) {
	water_valve(target, false);
}

static void create_specific_requests(void * target, struct request ** head) {
	struct chamber * chamber = (struct chamber *) target;
	create_request(head, chamber, "req_set_vat_target_p_", chamber->name, &set_target_p);
	create_request(head, chamber, "req_set_vat_target_aperture_", chamber->name, &set_target_aperture);
	create_request(head, chamber, "req_learn_vat_", chamber->name, &learn);
	create_request(head, chamber, "req_zero_vat_p_", chamber->name, &zero_p);
	create_request(head, chamber, "req_open_N2_v_", chamber->name, &open_N2_v);
	create_request(head, chamber, "req_close_N2_v_", chamber->name, &close_N2_v);
	create_request(head, chamber, "req_open_Ar_v_", chamber->name, &open_Ar_v);
	create_request(head, chamber, "req_close_Ar_v_", chamber->name, &close_Ar_v);
	create_request(head, chamber, "req_open_O2_v_", chamber->name, &open_O2_v);
	create_request(head, chamber, "req_close_O2_v_", chamber->name, &close_O2_v);
	create_request(head, chamber, "req_open_water_v_", chamber->name, &open_water_v);
	create_request(head, chamber, "req_close_water_v_", chamber->name, &close_water_v);
}

// Init

void init_sputt_chamber(struct chamber * chamber) {
	chamber->specific =  malloc(sizeof(struct sputt_workspace));
	memset(chamber->specific, 0, sizeof(struct sputt_workspace));
	// Callback assignment
	chamber->specific_build_status = &specific_build_status;
	chamber->specific_parse_status = &specific_parse_status;
	chamber->specific_dump_ws = &specific_dump_ws;
	chamber->create_requests = &create_specific_requests;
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
	chamber->get_ds_specific = &get_ds_specific;
}

// Config

void config_sputt_chamber(struct chamber * chamber) {
	int j;
	struct config_workspace * global_config = chamber->ws->config;
	struct config * config = (struct config *) malloc(sizeof(struct config));

	// Config
	chamber->config = (void *) config;
	config->p_rs485_unit = get_int_value_config(global_config, "p_rs485_unit");
	config->valve_cryo_sputt_rs485_addr = get_int_value_config(global_config, "valve_cryo_sputt_rs485_addr");
	config->valve_prim = get_int_value_config(global_config, "valve_prim_sputt");
	config->valve_vent = get_int_value_config(global_config, "valve_vent_sputt");
	config->valve_cryo_vent = get_int_value_config(global_config, "valve_cryo_vent_sputt");
	config->valve_cryo_to_prim = get_int_value_config(global_config, "valve_cryo_to_prim_sputt");
	config->valve_sputt_robot_open = get_int_value_config(global_config, "valve_sputt_robot_open");
	config->valve_sputt_robot_close = get_int_value_config(global_config, "valve_sputt_robot_close");
	config->valve_N2 = get_int_value_config(global_config, "valve_N2_sputt");
	config->valve_Ar = get_int_value_config(global_config, "valve_Ar_sputt");
	config->valve_O2 = get_int_value_config(global_config, "valve_O2_sputt");
	config->p_addr = get_int_value_config(global_config, "p_sputt_rs485_addr");
	config->p_cryo_addr = get_int_value_config(global_config, "p_cryo_sputt_rs485_addr");
	config->cryotemp_channel = get_int_value_config(global_config, "cryotemp_channel_sputt");
	config->rio_valve_prim_fb_unit = get_int_value_config(global_config, "rio_valve_prim_sputt_fb_unit");
	config->rio_valve_prim_fb_slot = get_int_value_config(global_config, "rio_valve_prim_sputt_fb_slot");
	config->rio_valve_prim_opened_fb_channel = get_int_value_config(global_config, "rio_valve_prim_sputt_opened_fb_channel");
	config->rio_valve_prim_closed_fb_channel = get_int_value_config(global_config, "rio_valve_prim_sputt_closed_fb_channel");
	config->rio_valve_cryo_to_prim_fb_unit = get_int_value_config(global_config, "rio_valve_cryo_to_prim_sputt_fb_unit");
	config->rio_valve_cryo_to_prim_fb_slot = get_int_value_config(global_config, "rio_valve_cryo_to_prim_sputt_fb_slot");
	config->rio_valve_cryo_to_prim_opened_fb_channel = get_int_value_config(global_config, "rio_valve_cryo_to_prim_sputt_opened_fb_channel");
	config->rio_valve_cryo_to_prim_closed_fb_channel = get_int_value_config(global_config, "rio_valve_cryo_to_prim_sputt_closed_fb_channel");
	config->rio_run_unit = get_int_value_config(global_config, "rio_run_cryo_sputt_unit");
	config->rio_run_slot = get_int_value_config(global_config, "rio_run_cryo_sputt_slot");
	config->rio_run_channel = get_int_value_config(global_config, "rio_run_cryo_sputt_channel");
	config->valve_water_cold = get_int_value_config(global_config, "valve_water_cold_sputt");
	config->valve_water_hot = get_int_value_config(global_config, "valve_water_hot_sputt");
	config->rio_water_flow_plasma_sources_fb_unit = get_int_value_config(global_config, "rio_water_flow_plasma_sources_fb_unit");
	config->rio_water_flow_plasma_sources_fb_slot = get_int_value_config(global_config, "rio_water_flow_plasma_sources_fb_slot");
	config->rio_water_flow_plasma_sources_fb_channel = get_int_value_config(global_config, "rio_water_flow_plasma_sources_fb_channel");
	config->rio_water_flow_plasma_sources_fb_max_flow = get_int_value_config(global_config, "rio_water_flow_plasma_sources_fb_max_flow");
	config->rio_water_flow_plasma_sources_fb_min_flow = get_int_value_config(global_config, "rio_water_flow_plasma_sources_fb_min_flow");
	config->rio_water_flow_plasma_sources_fb_max_voltage = get_int_value_config(global_config, "rio_water_flow_plasma_sources_fb_max_voltage");
	config->rio_water_flow_plasma_sources_fb_min_voltage = get_int_value_config(global_config, "rio_water_flow_plasma_sources_fb_min_voltage");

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

