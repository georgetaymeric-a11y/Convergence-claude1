/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef components_h
#define components_h

#include "../controller/controller.h"
#include "../common/debugging.h"

// Init chambers
void init_ll_chamber(struct chamber *);
void init_robot_chamber(struct chamber *);
void init_sputt_chamber(struct chamber *);
void init_prim_pump(struct pump *);
void init_cryo_compressor_pump(struct pump *);

// Config chambers
void config_ll_chamber(struct chamber *);
void config_robot_chamber(struct chamber *);
void config_sputt_chamber(struct chamber *);
void config_prim_pump(struct pump *);
void config_cryo_compressor_pump(struct pump *);

// Chamber link functions
void open_valve_ll_robot_chamber(void *, char *);
void close_valve_ll_robot_chamber(void *, char *);
void open_valve_sputt_robot_chamber(void *, char *);
void close_valve_sputt_robot_chamber(void *, char *);
void get_ds_trans_valve_ll_robot_chamber(struct data_source *);
void get_ds_trans_valve_sputt_robot_chamber(struct data_source *);

// Bans
bool ban_open_to_prim_v(struct chamber *);
bool ban_open_to_cryo_v(struct chamber *);
bool ban_open_cryo_to_prim_v(struct chamber *);
bool ban_start_cryo(struct chamber *);
bool ban_stop_cryo(struct chamber *);
bool ban_open_vent_v(struct chamber *);
bool ban_open_cryo_vent_v(struct chamber *);
bool ban_open_transfer_v(struct chamber *, struct chamber *);

// Simulation
void simulate_fr_p(struct data_source *);
void simulate_cryo_temp(struct data_source *);

void run_component(struct controller_workspace *, uint8_t, uint8_t, uint8_t, const char *, const char *, bool);

#endif /* components_h */
