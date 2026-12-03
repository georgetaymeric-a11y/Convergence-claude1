/*
 * Copyright (c) 2019-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#define _POSIX_C_SOURCE 200809L
#include <string.h>

#include "convergence.h"

struct workspace * create_workspace() {
	struct workspace * ws = (struct workspace *) malloc(sizeof(struct workspace));
	memset(ws, 0, sizeof(struct workspace));

	ws->status_alloced = STATUS_MAX_LENGTH;
	ws->status = (char *) malloc(ws->status_alloced);

	return ws;
}

void dump_ws(struct workspace * ws) {
	int i, j;
	struct chamber * chamber;
	struct pump * pump;
	pdebug("workspace:\n");
	pdebug("->num_chambers=%d\n", ws->num_chambers);
	for (i=0; i<ws->num_chambers; i++) {
		chamber = ws->chambers[i];
		pdebug("%-5s->chamber %d\n", chamber->name, i);
		pdebug("%-5s  ->closed_cryo_to_prim_v=%d %s\n", chamber->name, chamber->closed_cryo_to_prim_v, chamber->closed_cryo_to_prim_v_on ? "ON" : "OFF");
		pdebug("%-5s  ->closed_cryo_vent_v=%d %s\n", chamber->name, chamber->closed_cryo_vent_v, chamber->closed_cryo_vent_v_on ? "ON" : "OFF");
		pdebug("%-5s  ->closed_to_prim_v=%d %s\n", chamber->name, chamber->closed_to_prim_v, chamber->closed_to_prim_v_on ? "ON" : "OFF");
		pdebug("%-5s  ->closed_to_cryo_v=%d %s\n", chamber->name, chamber->closed_to_cryo_v, chamber->closed_to_cryo_v_on ? "ON" : "OFF");
		pdebug("%-5s  ->closed_vent_v=%d %s\n", chamber->name, chamber->closed_vent_v, chamber->closed_vent_v_on ? "ON" : "OFF");
		pdebug("%-5s  ->running_cryo=%d\n", chamber->name, chamber->running_cryo);
		pdebug("%-5s  ->cryo_temp=%f %s\n", chamber->name, chamber->cryo_temp, chamber->cryo_temp_on ? "ON" : "OFF");
		pdebug("%-5s  ->fr_p=%.3e %s\n", chamber->name, chamber->fr_p, chamber->fr_p_on ? "ON" : "OFF");
		pdebug("%-5s  ->cryo_pi_p=%.3e %s\n", chamber->name, chamber->cryo_pi_p, chamber->cryo_pi_p_on ? "ON" : "OFF");
		if (chamber->specific_dump_ws != NULL) chamber->specific_dump_ws(chamber);
		pdebug("%-5s  ->num_links=%d\n", chamber->name, (int) chamber->num_links);
		for (j=0; j<chamber->num_links; j++) {
			pdebug("%-5s  ->links[%d]:\n", chamber->name, j);
			pdebug("%-5s    ->name=%s\n", chamber->name, chamber->links[j]->name);
			pdebug("%-5s    ->closed_valve=%d %s\n", chamber->name, chamber->links[j]->closed_valve, chamber->links[j]->closed_valve_on ? " ON" : " OFF");
		}
	}
	for (i=0; i<ws->num_pumps; i++) {
		pump = ws->pumps[i];
		pdebug("%-5s->pump %d:\n", pump->name, i);
		pdebug("%-5s  ->running=%d\n", pump->name, pump->running);
		pdebug("%-5s  ->p=%.3e %s\n", pump->name, pump->p, pump->p_on ? " ON" : " OFF");
		pdebug("%-5s  ->inlet_v=%d %s\n", pump->name, pump->closed_inlet_v, pump->closed_inlet_v_on ? " ON" : " OFF");
		if (pump->specific_dump_ws != NULL) pump->specific_dump_ws(pump);
	}
}

void dump_p(struct workspace * ws) {
	int i;
	pdebug("");
	for (i=0; i<ws->num_pumps; i++) printf("%.3e\t", ws->pumps[i]->p);
	for (i=0; i<ws->num_chambers; i++) printf("%.3e\t%.3e\t", ws->chambers[i]->fr_p, ws->chambers[i]->cryo_pi_p);
	printf("\n");
}

struct chamber * init_chamber_common(struct workspace * ws, const char * name, int nb_links) {
	struct chamber * chamber = (struct chamber *) malloc(sizeof(struct chamber));
	memset(chamber, 0, sizeof(struct chamber));
	chamber->name = strdup(name);
	chamber->ws = ws;
	chamber->num_links = nb_links;
	chamber->links = (struct chamber_link **) malloc(chamber->num_links*sizeof(struct chamber_link *));
	return chamber;
}

struct chamber_link * new_link_chamber(const char * name, struct chamber * chamber0, struct chamber * chamber1) {
	struct chamber_link * link = (struct chamber_link *) malloc(sizeof(struct chamber_link));
	memset(link, 0, sizeof(struct chamber_link));
	link->name = strdup(name);
	link->chamber0 = chamber0;
	link->chamber1 = chamber1;
	return link;
}

struct pump * init_pump(struct workspace * ws, const char * name) {
	struct pump * pump = (struct pump *) malloc(sizeof(struct pump));
	memset(pump, 0, sizeof(struct pump));
	pump->name = strdup(name);
	pump->ws = ws;
	return pump;
}


void create_data_source(struct data_source ** head, void * target, const char * ds_name, const char * ds_suffix, void (* func)(struct data_source *), void * data_target) {
	struct data_source * ds;
	bool duplicate;
	char * name = (char *) malloc(REQUEST_STRING_LENGTH);
	strncpy(name, ds_name, REQUEST_STRING_LENGTH);
	strncat(name, ds_suffix, REQUEST_STRING_LENGTH-strlen(name)-1);
	// Look for duplicate
	ds = *head;
	duplicate = false;
	while (ds != NULL) {
		if (!strcmp(ds->name, name)) {
			duplicate=true;
			break;
		}
		ds = ds->next;
	}
	if (duplicate) {
		free(name);
		return;
	}
	ds = (struct data_source *) malloc(sizeof(struct data_source));
	memset(ds, 0, sizeof(struct data_source));
	ds->name = name;
	ds->target = target;
	ds->func = func;
	ds->data_target = data_target;
	ds->next = *head;
	//pdebug("creating data source %s at 0x%04x, next 0x%04x\n", ds->name, (unsigned long) ds, (unsigned long) *head);
	*head = ds;
}
