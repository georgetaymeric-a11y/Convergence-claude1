/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include <time.h>

#include "mdx.h"

struct mdx_workspace * init_mdx(const char * name, struct rio_workspace * rio_ws, int mode_slot, int mode_channel_1, int mode_channel_2, int water_ilk_slot, int water_ilk_channel, int on_off_slot, int on_off_channel_1, int on_off_channel_2, int setpoint_slot, int setpoint_channel, int current_fb_slot, int current_fb_channel, int power_fb_slot, int power_fb_channel, int voltage_fb_slot, int voltage_fb_channel, int setpoint_fb_slot, int setpoint_fb_channel, int on_off_fb_slot, int on_off_fb_channel, int setpoint_ok_fb_slot, int setpoint_ok_fb_channel) {
	struct mdx_workspace * ws = (struct mdx_workspace *) malloc(sizeof(struct mdx_workspace));
	ws->rio_ws = rio_ws;
	ws->name = strdup(name);
	ws->mode_slot = mode_slot;
	ws->mode_channel_1 = mode_channel_1;
	ws->mode_channel_2 = mode_channel_2;
	ws->water_ilk_slot = water_ilk_slot;
	ws->water_ilk_channel = water_ilk_channel;
	ws->on_off_slot = on_off_slot;
	ws->on_off_channel_1 = on_off_channel_1;
	ws->on_off_channel_2 = on_off_channel_2;
	ws->setpoint_slot = setpoint_slot;
	ws->setpoint_channel = setpoint_channel;
	ws->current_fb_slot = current_fb_slot;
	ws->current_fb_channel = current_fb_channel;
	ws->power_fb_slot = power_fb_slot;
	ws->power_fb_channel = power_fb_channel;
	ws->voltage_fb_slot = voltage_fb_slot;
	ws->voltage_fb_channel = voltage_fb_channel;
	ws->setpoint_fb_slot = setpoint_fb_slot;
	ws->setpoint_fb_channel = setpoint_fb_channel;
	ws->on_off_fb_slot = on_off_fb_slot;
	ws->on_off_fb_channel = on_off_fb_channel;
	ws->setpoint_ok_fb_slot = setpoint_ok_fb_slot;
	ws->setpoint_ok_fb_channel = setpoint_ok_fb_channel;
	return ws;
}

int free_mdx(struct mdx_workspace * ws) {
	free(ws->name);
	free(ws);
	return 0;
}

int set_current_mode_mdx(struct mdx_workspace * ws) {
	int res;
	res = set_bit_rio(ws->rio_ws, false, ws->mode_slot, ws->mode_channel_1);
	if (res < 0) return res;
	res = set_bit_rio(ws->rio_ws, true, ws->mode_slot, ws->mode_channel_2);
	return res;
}

int set_voltage_mode_mdx(struct mdx_workspace * ws) {
	int res;
	res = set_bit_rio(ws->rio_ws, true, ws->mode_slot, ws->mode_channel_1);
	if (res < 0) return res;
	res = set_bit_rio(ws->rio_ws, true, ws->mode_slot, ws->mode_channel_2);
	return res;
}

int set_power_mode_mdx(struct mdx_workspace * ws) {
	int res;
	res = set_bit_rio(ws->rio_ws, true, ws->mode_slot, ws->mode_channel_1);
	if (res < 0) return res;
	res = set_bit_rio(ws->rio_ws, false, ws->mode_slot, ws->mode_channel_2);
	return res;
}

int water_unlock_mdx(struct mdx_workspace * ws) {
	return set_bit_rio(ws->rio_ws, true, ws->water_ilk_slot, ws->water_ilk_channel);
}

int water_lock_mdx(struct mdx_workspace * ws) {
	return set_bit_rio(ws->rio_ws, false, ws->water_ilk_slot, ws->water_ilk_channel);
}

int power_on_mdx(struct mdx_workspace * ws) {
	int res;
	res = set_bit_rio(ws->rio_ws, true, ws->on_off_slot, ws->on_off_channel_1);
	if (res < 0) return res;
	res = set_bit_rio(ws->rio_ws, true, ws->on_off_slot, ws->on_off_channel_2);
	return res;
}

int power_off_mdx(struct mdx_workspace * ws) {
	int res;
	res = set_bit_rio(ws->rio_ws, false, ws->on_off_slot, ws->on_off_channel_1);
	if (res < 0) return res;
	res = set_bit_rio(ws->rio_ws, false, ws->on_off_slot, ws->on_off_channel_2);
	return res;
}

int set_current_mdx(struct mdx_workspace * ws, float current) {
	//TODO maybe set_something should do set_mode_something also ?
	uint16_t raw;
	// maximum is 1 A
	if (current > 1) current = 1;
	if (current < 0) current = 0;
	raw = 4095 * current; // 1 A corresponds to 0xfff = 4095 (10 V output)
	return set_word_rio(ws->rio_ws, raw, ws->setpoint_slot, ws->setpoint_channel);
}

int set_voltage_mdx(struct mdx_workspace * ws, float voltage) {
	uint16_t raw;
	// maximum is 1200 V
	if (voltage > 1200) voltage = 1200;
	if (voltage < 0) voltage = 0;
	raw = 4095 * voltage/1200; // 1200 V corresponds to 0xfff = 4095 (10 V output)
	pdebug("%s: raw: %d\n", ws->name, raw);
	return set_word_rio(ws->rio_ws, raw, ws->setpoint_slot, ws->setpoint_channel);
}

int set_power_mdx(struct mdx_workspace * ws, float power) {
	uint16_t raw;
	// maximum is 500 W
	if (power > 500) power = 500;
	if (power < 0) power = 0;
	raw = 4095 * power/500; // 500 W corresponds to 0xfff = 4095 (10 V output)
	pdebug("%s: raw: %d\n", ws->name, raw);
	return set_word_rio(ws->rio_ws, raw, ws->setpoint_slot, ws->setpoint_channel);
}

float raw_to_float(uint16_t raw, bool mode1, bool mode2) {
	if (!mode1 && mode2) return raw/16383.; // 1 A = 10V = 16383
	if (mode1 && mode2) return raw/16383.*1200; // 1200 V = 10V = 16383
	if (mode1 && !mode2) return raw/16383.*500; // 500 W = 10V = 16383
	pdebug("mdx: invalid modes\n");
	return -1;
}

int select_data_mdx(struct mdx_workspace * ws) {
	int res;
	uint16_t value_u, mode1, mode2;

	ws->reading_error = false;

	res = select_datum_rio(ws->rio_ws, ws->current_fb_slot, ws->current_fb_channel, &value_u);
	if (res < 0) pdebug("%s: error selecting current feedback datum\n", ws->name);
	ws->reading_error |= res < 0;
	ws->current_fb = raw_to_float(value_u, false, true);

	res = select_datum_rio(ws->rio_ws, ws->power_fb_slot, ws->power_fb_channel, &value_u);
	if (res < 0) pdebug("%s: error selecting power feedback datum\n", ws->name);
	ws->reading_error |= res < 0;
	ws->power_fb = raw_to_float(value_u, true, false);

	res = select_datum_rio(ws->rio_ws, ws->voltage_fb_slot, ws->voltage_fb_channel, &value_u);
	if (res < 0) pdebug("%s: error selecting voltage feedback datum\n", ws->name);
	ws->reading_error |= res < 0;
	ws->voltage_fb = raw_to_float(value_u, true, true);

	res = select_datum_rio(ws->rio_ws, ws->mode_slot, ws->mode_channel_1, &mode1);
	if (res < 0) pdebug("%s: error selecting regulation mode1 datum\n", ws->name);
	res = select_datum_rio(ws->rio_ws, ws->mode_slot, ws->mode_channel_2, &mode2);
	if (res < 0) pdebug("%s: error selecting regulation mode2 datum\n", ws->name);
	res = select_datum_rio(ws->rio_ws, ws->setpoint_fb_slot, ws->setpoint_fb_channel, &value_u);
	if (res < 0) pdebug("%s: error selecting setpoint feedback datum\n", ws->name);
	ws->reading_error |= res < 0;
	ws->setpoint_fb = raw_to_float(value_u, mode1, mode2);

	res = select_datum_rio(ws->rio_ws, ws->on_off_fb_slot, ws->on_off_fb_channel, &value_u);
	if (res < 0) pdebug("%s: error selecting powered state feedback datum\n", ws->name);
	ws->reading_error |= res < 0;
	ws->on_off_fb = value_u;

	res = select_datum_rio(ws->rio_ws, ws->setpoint_ok_fb_slot, ws->setpoint_ok_fb_channel, &value_u);
	if (res < 0) pdebug("%s: error selecting setpoint ok feedback datum\n", ws->name);
	ws->reading_error |= res < 0;
	ws->setpoint_ok_fb = value_u;

	return 0;
}

int get_data_mdx(struct mdx_workspace * ws) {
	int res;
	res = get_all_data_rio(ws->rio_ws);
	if (res < 0) pdebug("%s: error getting rio data\n", ws->name);
	res = select_data_mdx(ws);
	return res;
}
