/*
 * Copyright (c) 2019-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "../controller/controller.h"
#include "../common/states.h"
/*
bool closed_all_prim_v(struct workspace * ws, struct chamber * except, bool cryo) {
	int i;
	struct chamber * chamber;
	bool all_closed;
	if (cryo) all_closed = (!except->closed_cryo_to_prim_v_on || except->closed_cryo_to_prim_v==state_off);
	else      all_closed = (!except->closed_to_prim_v_on      || except->closed_to_prim_v==state_off);
	for (i=0; i<ws->num_chambers; i++) {
		chamber = ws->chambers[i];
		if (chamber != except) {
			all_closed = all_closed ||
				     (!chamber->closed_to_prim_v_on      || chamber->closed_to_prim_v==1) ||
				     (!chamber->closed_cryo_to_prim_v_on || chamber->closed_cryo_to_prim_v==1);
		}
	}
	return all_closed;
}
*/

bool ban_open_to_prim_v(struct chamber * chamber) {
	struct workspace * ws = chamber->ws;
	struct chamber_link * chamber_link;
	bool ban;
	int j;
	ban = (chamber->closed_to_cryo_v_on           && chamber->closed_to_cryo_v!=state_off) ||
	      (chamber->fr_p_on && ws->pumps[0]->p_on && chamber->fr_p < ws->pumps[0]->p);
	for (j=0; j<chamber->num_links; j++) {
		chamber_link = chamber->links[j];
		ban = ban || (chamber_link->closed_valve_on && chamber_link->closed_valve!=state_off);
	}
	if (ban) pdebug("%s: ban_open_to_prim_v\n", chamber->name);
	return ban;
}

bool ban_open_to_cryo_v(struct chamber * chamber) {
	bool ban;
	ban = (chamber->fr_p_on             && chamber->fr_p > 1e-1) ||
	      (chamber->cryo_temp_on        && chamber->cryo_temp > 30) ||
	      (chamber->closed_vent_v_on    && chamber->closed_vent_v!=state_off) ||
	      (chamber->closed_to_prim_v_on && chamber->closed_to_prim_v!=state_off) ||
	      !chamber->running_cryo;
	if (ban) pdebug("%s: ban_open_to_cryo_v\n", chamber->name);
	return ban;
}

bool ban_open_cryo_to_prim_v(struct chamber * chamber) {
	bool ban;
	ban = (chamber->cryo_pi_p_on         && chamber->cryo_pi_p < 1e-2) ||
	      (chamber->closed_to_cryo_v_on  && chamber->closed_to_cryo_v!=state_off) ||
	      chamber->running_cryo;
	if (ban) pdebug("%s: ban_open_cryo_to_prim_v\n", chamber->name);
	return ban;
}

bool ban_start_cryo(struct chamber * chamber) {
	bool ban;
	ban = (chamber->cryo_pi_p_on             && chamber->cryo_pi_p > 1e-1) ||
	      (chamber->closed_to_cryo_v_on      && chamber->closed_to_cryo_v!=state_off) ||
	      (chamber->closed_cryo_to_prim_v_on && chamber->closed_cryo_to_prim_v!=state_off) ||
	      (chamber->closed_cryo_vent_v_on    && chamber->closed_cryo_vent_v!=state_off);
	if (ban) pdebug("%s: ban_start_cryo_pump\n", chamber->name);
	return ban;
}

bool ban_stop_cryo(struct chamber * chamber) {
	bool ban;
	ban = (chamber->closed_to_cryo_v_on      && chamber->closed_to_cryo_v!=state_off);
	if (ban) pdebug("%s: ban_stop_cryo_pump\n", chamber->name);
	return ban;
}

bool ban_open_vent_v(struct chamber * chamber) {
	struct chamber_link * chamber_link;
	bool ban;
	int j;
	ban = (chamber->closed_to_cryo_v_on  && chamber->closed_to_cryo_v!=state_off) ||
	      (chamber->closed_to_prim_v_on  && chamber->closed_to_prim_v!=state_off);
	for (j=0; j<chamber->num_links; j++) {
		chamber_link = chamber->links[j];
		ban = ban || (chamber_link->closed_valve_on && chamber_link->closed_valve!=state_off);
	}
	if (ban) pdebug("%s: ban_open_vent_v\n", chamber->name);
	return ban;
}

bool ban_open_cryo_vent_v(struct chamber * chamber) {
	//struct chamber_link * chamber_link;
	bool ban;
	ban = (chamber->closed_to_cryo_v_on  && chamber->closed_to_cryo_v!=state_off) ||
	      (chamber->running_cryo);
	if (ban) pdebug("%s: ban_open_cryo_vent_v\n", chamber->name);
	return ban;
}

bool ban_open_transfer_v(struct chamber * chamber0, struct chamber * chamber1) {
	// ban if any of the chambers has the cryo valve opened but not cryopumping
	bool both_low_pressure = chamber0->fr_p < 2e-2 && chamber1->fr_p < 2e-2;
	bool both_mid_pressure = chamber0->fr_p < 10 && chamber1->fr_p < 10;
	float pressure_ratio = fabsf(fmax(chamber0->fr_p, chamber1->fr_p) / fmin(chamber0->fr_p, chamber1->fr_p));
	bool chamber0_cryo_v_opened = chamber0->closed_to_cryo_v_on && chamber0->closed_to_cryo_v!=state_off;
	bool chamber1_cryo_v_opened = chamber1->closed_to_cryo_v_on && chamber1->closed_to_cryo_v!=state_off;
	bool chamber0_high_cryo_temp = chamber0->cryo_temp_on && chamber0->cryo_temp > 30;
	bool chamber1_high_cryo_temp = chamber1->cryo_temp_on && chamber1->cryo_temp > 30;
	bool ban_chamber0 = chamber0_cryo_v_opened && (!chamber0->running_cryo || chamber0_high_cryo_temp);
	bool ban_chamber1 = chamber1_cryo_v_opened && (!chamber1->running_cryo || chamber1_high_cryo_temp);
	bool ban_pressures = !both_low_pressure && ((both_mid_pressure && pressure_ratio > 10) || pressure_ratio > 2);
	bool ban = ban_chamber0 || ban_chamber1 || ban_pressures;
	if (ban) {
		pdebug("%s: ban_open_transfer_v %s\n", chamber0->name, chamber1->name);
		pdebug("%s: ban_chamber0: %d", ban_chamber0);
		pdebug("%s: ban_chamber1: %d", ban_chamber1);
		pdebug("%s: ban_pressures: %d", ban_pressures);
	}
	return ban;
}
