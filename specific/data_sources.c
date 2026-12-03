/*
 * Copyright (c) 2021-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "data_sources.h"
#include "../common/states.h"

int get_p_pfeiffer_ds(struct data_source * ds, int address) {
	struct chamber * chamber = (struct chamber *) ds->target;
	struct pfeiffer_workspace * pfeiffer_ws = ((struct controller_workspace *) chamber->ws->specific)->pfeiffer_ws;
	return get_p_pfeiffer(pfeiffer_ws, address, (float *) ds->data_target);
}

int get_datum_rio_ds(struct data_source * ds, int unit_nb, int slot_nb, int datum_nb) {
	int res;
	uint16_t datum;
	struct chamber * target = (struct chamber *) ds->target;
	struct controller_workspace * c_ws = (struct controller_workspace *) target->ws->specific;
	struct rio_workspace * rio_ws;
	if (unit_nb == 2) rio_ws = c_ws->rio2_ws;
	else rio_ws = c_ws->rio1_ws;
	res = select_datum_rio(rio_ws, slot_nb, datum_nb, &datum);
	if (res < 0) return res;
	bool * valve_status = (bool *) ds->data_target;
	*valve_status = datum;
	return 0;
}

int get_valve_status_air_ds(struct data_source * ds, int air_nb) {
	struct airdist_workspace * airdist_ws = ((struct controller_workspace *) ((struct chamber *) ds->target)->ws->specific)->airdist_ws;
	return get_valve_status_airdist(airdist_ws, air_nb, (int8_t *) ds->data_target);
}


int get_valve_status_rio_air_ds(struct data_source * ds, int air_opened_nb, int air_closed_nb, int rio_unit_nb, int rio_slot_nb, int rio_datum_opened_nb, int rio_datum_closed_nb) {
	struct chamber * target = (struct chamber *) ds->target;
	int8_t * valve_closed_status = (int8_t *) ds->data_target;
	struct airdist_workspace * airdist_ws = ((struct controller_workspace *) target->ws->specific)->airdist_ws;
	struct controller_workspace * c_ws = (struct controller_workspace *) target->ws->specific;
	struct rio_workspace * rio_ws;
	uint16_t rio_opened, rio_closed;
	bool air_opened, air_closed;
	int res;

	// rio
	if (rio_unit_nb == 2) rio_ws = c_ws->rio2_ws;
	else rio_ws = c_ws->rio1_ws;
	res = select_datum_rio(rio_ws, rio_slot_nb, rio_datum_opened_nb, &rio_opened);
	if (res < 0) return res;
	res = select_datum_rio(rio_ws, rio_slot_nb, rio_datum_closed_nb, &rio_closed);
	if (res < 0) return res;

	// air
	select_valve_airdist(airdist_ws, air_opened_nb, &air_opened);
	if (air_closed_nb != 0) select_valve_airdist(airdist_ws, air_closed_nb, &air_closed);

	//printf("rio_unit_nb=%d, rio_slot_nb=%d, rio_datum_opened_nb=%d, rio_datum_closed_nb=%d, opened=%d closed=%d\n", rio_unit_nb, rio_slot_nb, rio_datum_opened_nb, rio_datum_closed_nb, rio_opened, rio_closed);
	//printf("air_opened_nb=%d, air_closed_nb=%d, air_opened=%d, air_closed=%d\n", air_opened_nb, air_closed_nb, air_opened, air_closed);

	*valve_closed_status = state_undef; // undefined state

	if (air_closed_nb != 0) { // bistable air
		if (rio_closed && !rio_opened) {
			if (air_closed && !air_opened)       *valve_closed_status = state_off; // valve closed
			else if (!air_closed && air_opened)  *valve_closed_status = state_oning; // valve opening
			else if (!air_closed && !air_opened) *valve_closed_status = state_off; // valve closed
		} else if (!rio_closed && rio_opened) {
			if (!air_closed && air_opened)       *valve_closed_status = state_on; // valve opened
			else if (air_closed && !air_opened)  *valve_closed_status = state_offing; // valve closing
			else if (!air_closed && !air_opened) *valve_closed_status = state_on; // valve opened
		} else if (!rio_closed && !rio_opened) {
			if (!air_closed && air_opened)       *valve_closed_status = state_oning; // valve opening
			else if (air_closed && !air_opened)  *valve_closed_status = state_offing; // valve closing
		}
	} else { // monostable air, normally closed
		if (rio_closed && !rio_opened) {
			if (!air_opened) *valve_closed_status = state_off; // valve closed
			else             *valve_closed_status = state_oning; // valve opening
		} else if (!rio_closed && rio_opened) {
			if (!air_opened) *valve_closed_status = state_offing; // valve closing
			else             *valve_closed_status = state_on; // valve opened
		} else if (!rio_closed && !rio_opened) {
			if (!air_opened) *valve_closed_status = state_offing; // valve closing
			else             *valve_closed_status = state_oning; // valve opening
		}
	}

	//printf("valve_closed_status=%d\n", *valve_closed_status);
	return 0;
}

void get_datum_cryotemp_ds(struct data_source * ds, int channel) {
	struct chamber * target = (struct chamber *) ds->target;
	float * temp = (float *) ds->data_target;
	*temp = ((struct controller_workspace *) target->ws->specific)->cryotemp_ws->temps[channel];
}

float water_flow_from_voltage(float voltage, float max_flow, float min_flow, float max_voltage, float min_voltage) {
	float flow = (max_flow-min_flow)/(max_voltage-min_voltage)*(voltage-min_voltage) + min_flow;
	return flow < min_flow ? 0 : flow;
}

void get_water_flow_ds(struct controller_workspace * c_ws, int water_flow_unit, int water_flow_slot, int water_flow_channel, float max_flow, float min_flow, float max_voltage, float min_voltage, float * water_flow) {
	struct rio_workspace * rio_ws = water_flow_unit==1 ? c_ws->rio1_ws : c_ws->rio2_ws;
	uint16_t value;
	float voltage;
	int res;
	res = select_datum_rio(rio_ws, water_flow_slot, water_flow_channel, &value);
	if (res < 0) {
		*water_flow = -1;
		return;
	}
	voltage = 10.*value/16383.;
	*water_flow = water_flow_from_voltage(voltage, max_flow, min_flow, max_voltage, min_voltage);
	//pdebug("get_water_flow_ds: unit %d, slot %d, channel %d -> water_flow = %.2f L/min\n", water_flow_unit, water_flow_slot, water_flow_channel, *water_flow);
}
