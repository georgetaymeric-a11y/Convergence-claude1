/*
 * Copyright (c) 2022-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "plasmapowerclient.h"

#include <stdlib.h>

#include "client/client.h"
#include "common/states.h"
#include "common/mdx.h"
#include "rfpp.h"

struct ppclient_workspace * init_ppclient(struct client_workspace * c_ws, struct config_workspace * config, float * flow) {
	int i;
	struct ppclient_workspace * ppclient_ws = (struct ppclient_workspace *) malloc(sizeof(struct ppclient_workspace));
	memset(ppclient_ws, 0, sizeof(struct ppclient_workspace));
	ppclient_ws->c_ws = c_ws;
	ppclient_ws->rio_ws = c_ws->rio_ws;
	ppclient_ws->ps_water_flow_max = get_float_value_config(config, "plasma_source_water_flow_max");
	ppclient_ws->ps_water_flow_min = get_float_value_config(config, "plasma_source_water_flow_min");
	ppclient_ws->flow = flow;
	ppclient_ws->nb_plasma_power = get_int_value_config(config, "plasma_power_number");
	ppclient_ws->plasma_power = (struct pp_workspace **) malloc(ppclient_ws->nb_plasma_power*sizeof(struct pp_workspace *));
	char pp_param_prefix[50] = "pp1";
	const char * pp_type;
	for (i=0; i<ppclient_ws->nb_plasma_power; i++) {
		ppclient_ws->plasma_power[i] = (struct pp_workspace *) malloc(sizeof(struct pp_workspace));
		pp_param_prefix[2] = '1' + i; //works if i<9
		ppclient_ws->plasma_power[i]->name = get_string_value_config(config, strcpy(pp_param_prefix+3, "_name")-3);
		pp_type = get_string_value_config(config, strcpy(pp_param_prefix+3, "_type")-3);
		int len = strlen(pp_type);
		if (!strcmp("mdx", pp_type)) {
			ppclient_ws->plasma_power[i]->type = mdx;
			ppclient_ws->plasma_power[i]->ws = (void *) init_mdx(ppclient_ws->plasma_power[i]->name, ppclient_ws->rio_ws,
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_mode_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_mode_channel_1")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_mode_channel_2")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_water_ilk_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_water_ilk_channel")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_on_off_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_on_off_channel_1")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_on_off_channel_2")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_setpoint_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_setpoint_channel")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_current_fb_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_current_fb_channel")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_power_fb_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_power_fb_channel")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_voltage_fb_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_voltage_fb_channel")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_setpoint_fb_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_setpoint_fb_channel")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_on_off_fb_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_on_off_fb_channel")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_setpoint_ok_fb_slot")-len),
			                                                     get_int_value_config(config, strcpy(pp_param_prefix+len, "_setpoint_ok_fb_channel")-len));
		}
		if (!strcmp("rfpp", pp_type)) {
			ppclient_ws->plasma_power[i]->type = rfpp;
			ppclient_ws->plasma_power[i]->ws = (void *) init_rfpp(ppclient_ws->plasma_power[i]->name,
									      get_string_value_config(config, strcpy(pp_param_prefix+len, "_ip_address")-len),
									      get_int_value_config(config, strcpy(pp_param_prefix+len, "_port")-len));
		}
		if (!strcmp("pdc", pp_type)) {
			ppclient_ws->plasma_power[i]->type = pdc;
		}
	}
	return ppclient_ws;
}

void free_ppclient(struct ppclient_workspace * ppclient_ws) {
	int i;
	for (i=0; i<ppclient_ws->nb_plasma_power; i++) {
		free_mdx(ppclient_ws->plasma_power[i]->ws);
		//do not free plasma_power[i]->name because it's a reference to the config string
		free(ppclient_ws->plasma_power[i]);
	}
	free(ppclient_ws->plasma_power);
	ppclient_ws->plasma_power = NULL;
	ppclient_ws->nb_plasma_power = 0;
	free(ppclient_ws);
}

int get_nb_ppclient(struct ppclient_workspace * ppclient_ws) {
	return ppclient_ws->nb_plasma_power;
}

enum pp_type get_type_ppclient(struct ppclient_workspace * ppclient_ws, int i) {
	if (i > ppclient_ws->nb_plasma_power || i < 0) return -1;
	return ppclient_ws->plasma_power[i]->type;
}

const char * get_name_ppclient(struct ppclient_workspace * ppclient_ws, int i) {
	if (i > ppclient_ws->nb_plasma_power || i < 0) return NULL;
	return ppclient_ws->plasma_power[i]->name;
}

int get_id_ppclient(struct ppclient_workspace * ppclient_ws, const char * name) {
	for (int i=0; i<ppclient_ws->nb_plasma_power; i++) {
		if (!strcmp(ppclient_ws->plasma_power[i]->name, name)) return i;
	}
	return -1;
}

int set_reg_ppclient(struct ppclient_workspace * ppclient_ws, int i, int reg) {
	int res;
	if (i > ppclient_ws->nb_plasma_power || i < 0) return -1;
	if (ppclient_ws->plasma_power[i]->type == mdx) {
		switch (reg) {
			case 0: res = set_current_mode_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws); break;
			case 1: res = set_voltage_mode_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws); break;
			case 2: res = set_power_mode_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws); break;
			default: res = -1; break;
		}
		if (res < 0) return -2;
		return 0;
	}
	return -10;
}

int set_value_reg_ppclient(struct ppclient_workspace * ppclient_ws, int i, int reg, float value_reg) {
	int res;
	if (i > ppclient_ws->nb_plasma_power || i < 0) return -1;
	if (ppclient_ws->plasma_power[i]->type == mdx) {
		switch (reg) {
			case 0: res = set_current_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws, value_reg); break;
			case 1: res = set_voltage_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws, value_reg); break;
			case 2: res = set_power_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws, value_reg); break;
			default: res = -1; break;
		}
		if (res < 0) return -2;
		return 0;
	} else if (ppclient_ws->plasma_power[i]->type == rfpp) {
		switch (reg) {
			case 0: res = set_power_rfpp((struct rfpp_workspace *) ppclient_ws->plasma_power[i]->ws, value_reg); break;
			default: res = -1; break;
		}
		if (res < 0) return -2;
		return 0;
	}
	return -10;
}

int power_on_ppclient(struct ppclient_workspace * ppclient_ws, int i) {
	// return values are interpreted by ProcessRunner
	int res;
	if (*ppclient_ws->flow < ppclient_ws->ps_water_flow_min || *ppclient_ws->flow > ppclient_ws->ps_water_flow_max) return -4;
	if (i > ppclient_ws->nb_plasma_power || i < 0) return -1;
	if (ppclient_ws->plasma_power[i]->type == mdx) {
		res = power_on_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws);
		if (res < 0) return -2;
		res = water_unlock_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws);
		if (res < 0) return -3;
		return 0;
	} else if (ppclient_ws->plasma_power[i]->type == rfpp) {
		res = power_on_rfpp((struct rfpp_workspace *) ppclient_ws->plasma_power[i]->ws);
		if (res < 0) return -2;
	}
	return -10;
}

int power_off_ppclient(struct ppclient_workspace * ppclient_ws, int i) {
	int res;
	if (i > ppclient_ws->nb_plasma_power || i < 0) return -1;
	if (ppclient_ws->plasma_power[i]->type == mdx) {
		res = power_off_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws);
		if (res < 0) return -2;
		res = water_lock_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws);
		if (res < 0) return -3;
		return 0;
	} else if (ppclient_ws->plasma_power[i]->type == rfpp) {
		res = power_off_rfpp((struct rfpp_workspace *) ppclient_ws->plasma_power[i]->ws);
		if (res < 0) return -2;
	}
	return -10;
}

void set_readings_ppclient(struct ppclient_workspace * ppclient_ws) {
	int i;
	for (i=0; i<ppclient_ws->nb_plasma_power; i++) {
		if (ppclient_ws->plasma_power[i]->type == mdx) select_data_mdx((struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws);
	}
}

bool get_error_readings_ppclient(struct ppclient_workspace * ppclient_ws, int i) {
	if (i > ppclient_ws->nb_plasma_power || i < 0) return true;
	if (ppclient_ws->plasma_power[i]->type == mdx) {
		struct mdx_workspace * mdx_ws = (struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws;
		return mdx_ws->reading_error;
	}
	return true;
}

float get_float_reading_ppclient(struct ppclient_workspace * ppclient_ws, int i, int reading) {
	if (i > ppclient_ws->nb_plasma_power || i < 0) return -1;
	if (ppclient_ws->plasma_power[i]->type == mdx) {
		struct mdx_workspace * mdx_ws = (struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws;
		switch (reading) {
			case 0: return mdx_ws->current_fb;
			case 1: return mdx_ws->voltage_fb;
			case 2: return mdx_ws->power_fb;
			case 3: return mdx_ws->setpoint_fb;
			default: return -2;
		}
	} else if (ppclient_ws->plasma_power[i]->type == mdx) {
		struct rfpp_workspace * rfpp_ws = (struct rfpp_workspace *) ppclient_ws->plasma_power[i]->ws;
		float value;
		switch (reading) {
			case 0: get_forward_power_rfpp(rfpp_ws, &value); break;
			case 1: get_reflected_power_rfpp(rfpp_ws, &value); break;
			case 2: get_setpoint_power_rfpp(rfpp_ws, &value); break;
			default: return -2;
		}
		return value;
	}
	return -10;
}

bool get_bool_reading_ppclient(struct ppclient_workspace * ppclient_ws, int i, int reading) {
	if (i > ppclient_ws->nb_plasma_power || i < 0) return -1;
	if (ppclient_ws->plasma_power[i]->type == mdx) {
		struct mdx_workspace * mdx_ws = (struct mdx_workspace *) ppclient_ws->plasma_power[i]->ws;
		switch (reading) {
			case 4: return mdx_ws->on_off_fb;
			case 5: return mdx_ws->setpoint_ok_fb;
			default: return -2;
		}
	}
	return -10;
}

bool open_water_ppclient(struct ppclient_workspace * ppclient_ws) {
	return sputtWaterValveChangeState(ppclient_ws->c_ws, state_on, NULL);
}

bool close_water_ppclient(struct ppclient_workspace * ppclient_ws) {
	return sputtWaterValveChangeState(ppclient_ws->c_ws, state_off, NULL);
}

