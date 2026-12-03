/*
 * Copyright (c) 2021-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "../common/convergence.h"
#include "components.h"
#include "../controller/controller.h"

void init_devices(struct workspace * ws) {
	struct controller_workspace * c_ws = (struct controller_workspace *) ws->specific;
	int res;

	pdebug("initializing rio1...\n");
	c_ws->rio1_ws = init_rio("rio1", get_string_value_config(ws->config, "rio1_ip"));

	pdebug("connecting rio1...\n");
	res = connect_rio(c_ws->rio1_ws);
	if (res < 0) pdebug("error connecting to rio1\n");

	pdebug("initializing rio2...\n");
	c_ws->rio2_ws = init_rio("rio2", get_string_value_config(ws->config, "rio2_ip"));

	pdebug("connecting rio2...\n");
	res = connect_rio(c_ws->rio2_ws);
	if (res < 0) pdebug("error connecting to rio2\n");

	pdebug("initializing pfeiffer bus...\n");
	c_ws->pfeiffer_ws = init_pfeiffer("pfeiffer", get_string_value_config(ws->config, "pfeiffer_ip"), get_int_value_config(ws->config, "pfeiffer_port"));
	launch_get_data_thread_pfeiffer(c_ws->pfeiffer_ws);

	pdebug("initializing vat bus...\n");
	c_ws->vat_ws = init_vat("sputt_vat", get_string_value_config(ws->config, "vat_ip"), get_int_value_config(ws->config, "vat_port"));
	config_vat(c_ws->vat_ws, get_int_value_config(ws->config, "valve_cryo_sputt_rs485_addr"), get_float_value_config(ws->config, "valve_cryo_sputt_full_scale_torrs"));
	launch_get_data_thread_vat(c_ws->vat_ws, get_int_value_config(ws->config, "valve_cryo_sputt_rs485_addr"));

	pdebug("initializing cryotemp...\n");
	c_ws->cryotemp_ws = init_cryotemp("cryotemp", get_string_value_config(ws->config, "cryotemp_ip"));

	pdebug("initializing airdist...\n");
	c_ws->airdist_ws = init_airdist("airdist", get_string_value_config(ws->config, "airdist_ip"));
}

void create_components(struct workspace * ws) {
	// Create existing chambers
	struct chamber * ll, * robot, * sputt;

	ws->num_pumps = 2;
	ws->pumps = (struct pump **) malloc(ws->num_pumps*sizeof(struct pump *));
	ws->pumps[0] = init_pump(ws, "prim");
	ws->pumps[1] = init_pump(ws, "cryo_compressor");

	ws->num_chambers = 3;
	ws->chambers = (struct chamber **) malloc(ws->num_chambers*sizeof(struct chamber *));
	
	// Create chambers
	ll = init_chamber_common(ws, "ll", 1);
	robot = init_chamber_common(ws, "robot", 2);
	sputt = init_chamber_common(ws, "sputt", 1);
	
	// Create links between chambers
	ll->links[0] = new_link_chamber("ll_robot", ll, robot);
	robot->links[0] = ll->links[0];

	sputt->links[0] = new_link_chamber("sputt_robot", sputt, robot);
	robot->links[1] = sputt->links[0];

	// Store chambers
	ws->chambers[0] = ll;
	ws->chambers[1] = robot;
	ws->chambers[2] = sputt;
}

void init_components(struct workspace * ws) {
	init_ll_chamber(ws->chambers[0]);
	init_robot_chamber(ws->chambers[1]);
	init_sputt_chamber(ws->chambers[2]);
	init_prim_pump(ws->pumps[0]);
	init_cryo_compressor_pump(ws->pumps[1]);
}

void config_components(struct workspace * ws) {
	config_ll_chamber(ws->chambers[0]);
	config_robot_chamber(ws->chambers[1]);
	config_sputt_chamber(ws->chambers[2]);
	config_prim_pump(ws->pumps[0]);
	config_cryo_compressor_pump(ws->pumps[1]);
}

void create_data_sources(struct workspace * ws) {
	struct chamber * chamber;
	struct chamber_link * chamber_link;
	struct pump * pump;
	int i, j;
	ws->data_sources = NULL;
	for (i=0; i<ws->num_chambers; i++) {
		chamber = ws->chambers[i];
		create_data_source(&ws->data_sources, chamber, "fr_p_", chamber->name, chamber->get_ds_fr_p, &chamber->fr_p);
		create_data_source(&ws->data_sources, chamber, "cryo_pi_p_", chamber->name, chamber->get_ds_cryo_pi_p, &chamber->cryo_pi_p);
		create_data_source(&ws->data_sources, chamber, "prim_v_", chamber->name, chamber->get_ds_prim_v, &chamber->closed_to_prim_v);
		create_data_source(&ws->data_sources, chamber, "cryo_v_", chamber->name, chamber->get_ds_cryo_v, &chamber->closed_to_cryo_v);
		create_data_source(&ws->data_sources, chamber, "vent_v_", chamber->name, chamber->get_ds_vent_v, &chamber->closed_vent_v);
		create_data_source(&ws->data_sources, chamber, "cryo_to_prim_v_", chamber->name, chamber->get_ds_cryo_to_prim_v, &chamber->closed_cryo_to_prim_v);
		create_data_source(&ws->data_sources, chamber, "cryo_vent_v_", chamber->name, chamber->get_ds_cryo_vent_v, &chamber->closed_cryo_vent_v);
		create_data_source(&ws->data_sources, chamber, "cryo_temp_", chamber->name, chamber->get_ds_cryo_temp, &chamber->cryo_temp);
		create_data_source(&ws->data_sources, chamber, "running_cryo_", chamber->name, chamber->get_ds_running_cryo, &chamber->running_cryo);
		create_data_source(&ws->data_sources, chamber, "specific_", chamber->name, chamber->get_ds_specific, &chamber->specific);
		for (j=0; j<chamber->num_links; j++) {
			chamber_link = chamber->links[j];
			create_data_source(&ws->data_sources, chamber_link->chamber1, "trans_valve_", chamber_link->name, chamber_link->get_ds_trans_valve, &chamber_link->closed_valve);
		}
	}
	for (i=0; i<ws->num_pumps; i++) {
		pump = ws->pumps[i];
		create_data_source(&ws->data_sources, pump, "pi_p_", pump->name, pump->get_ds_p, &pump->p);
		create_data_source(&ws->data_sources, pump, "inlet_v_", pump->name, pump->get_ds_inlet_v, &pump->closed_inlet_v);
		create_data_source(&ws->data_sources, pump, "running_", pump->name, pump->get_ds_running, &pump->running);
		create_data_source(&ws->data_sources, pump, "specific_", pump->name, pump->get_ds_specific, &pump->specific);
	}
}

void run_component(struct controller_workspace * c_ws, uint8_t rio_unit, uint8_t rio_slot, uint8_t rio_channel, const char * type, const char * name, bool param) {
        struct rio_workspace * rio_ws;
        if (rio_unit == 1) rio_ws = c_ws->rio1_ws;
        else rio_ws = c_ws->rio2_ws;
        if (param) pdebug("starting %s %s...\n", type, name);
        else pdebug("stopping %s %s...\n", type, name);
        set_bit_rio(rio_ws, param, rio_slot, rio_channel);
}

