/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef MDX_H
#define MDX_H

#include "rio.h"

struct mdx_workspace {
	struct rio_workspace * rio_ws;
	char * name;
	int mode_slot, mode_channel_1, mode_channel_2;
	int water_ilk_slot, water_ilk_channel;
	int on_off_slot, on_off_channel_1, on_off_channel_2;
	int setpoint_slot, setpoint_channel;
	int current_fb_slot, current_fb_channel;
	int power_fb_slot, power_fb_channel;
	int voltage_fb_slot, voltage_fb_channel;
	int setpoint_fb_slot, setpoint_fb_channel;
	int on_off_fb_slot, on_off_fb_channel;
	int setpoint_ok_fb_slot, setpoint_ok_fb_channel;
	float current_fb, power_fb, voltage_fb, setpoint_fb;
	bool setpoint_ok_fb, on_off_fb;
	bool reading_error;
};

struct mdx_workspace * init_mdx(const char *, struct rio_workspace *, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int, int);
int free_mdx(struct mdx_workspace *);
int set_current_mode_mdx(struct mdx_workspace *);
int set_voltage_mode_mdx(struct mdx_workspace *);
int set_power_mode_mdx(struct mdx_workspace *);
int water_unlock_mdx(struct mdx_workspace *);
int water_lock_mdx(struct mdx_workspace *);
int power_on_mdx(struct mdx_workspace *);
int power_off_mdx(struct mdx_workspace *);
int set_current_mdx(struct mdx_workspace *, float);
int set_voltage_mdx(struct mdx_workspace *, float);
int set_power_mdx(struct mdx_workspace *, float);
int select_data_mdx(struct mdx_workspace *);
int get_data_mdx(struct mdx_workspace *);

#endif // MDX_H
