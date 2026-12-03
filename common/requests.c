/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#define _POSIX_C_SOURCE 200809L
#include <string.h>

#include "convergence.h"

void create_request(struct request ** head, void * target, const char * request_name, const char * request_suffix, void (* func)(void *, char *)) {
	// Create and fill request structure
	struct request * request;
	bool duplicate;
	char * name = (char *) malloc(REQUEST_STRING_LENGTH);
	strncpy(name, request_name, REQUEST_STRING_LENGTH);
	strncat(name, request_suffix, REQUEST_STRING_LENGTH-strlen(name)-1);
	// Look for duplicate
	request = *head;
	duplicate = false;
	while (request != NULL) {
		if (!strcmp(request->name, name)) {
			duplicate=true;
			break;
		}
		request = request->next;
	}
	if (duplicate) {
		free(name);
		return;
	}
	request = (struct request *) malloc(sizeof(struct request));
	memset(request, 0, sizeof(struct request));
	request->name = name;
	request->target = target;
	request->func = func;
	request->next = *head;
	*head = request;
}

void create_requests(struct workspace * ws) {
	// Define the list of requests that can be treated
	struct chamber * chamber;
	struct chamber_link * chamber_link;
	struct pump * pump;
	int i, j;
	ws->request_string_alloced = REQUEST_STRING_LENGTH;
	ws->request_string = (char *) malloc(ws->request_string_alloced);
	ws->request_string[0] = 0;
	ws->request_queue = NULL;
	for (i=0; i<ws->num_chambers; i++) {
		chamber = ws->chambers[i];
		create_request(&ws->request_queue, chamber, "req_open_to_prim_v_", chamber->name, chamber->open_to_prim_v);
		create_request(&ws->request_queue, chamber, "req_close_to_prim_v_", chamber->name, chamber->close_to_prim_v);
		create_request(&ws->request_queue, chamber, "req_open_to_cryo_v_", chamber->name, chamber->open_to_cryo_v);
		create_request(&ws->request_queue, chamber, "req_close_to_cryo_v_", chamber->name, chamber->close_to_cryo_v);
		create_request(&ws->request_queue, chamber, "req_open_vent_v_", chamber->name, chamber->open_vent_v);
		create_request(&ws->request_queue, chamber, "req_close_vent_v_", chamber->name, chamber->close_vent_v);
		create_request(&ws->request_queue, chamber, "req_open_cryo_to_prim_v_", chamber->name, chamber->open_cryo_to_prim_v);
		create_request(&ws->request_queue, chamber, "req_close_cryo_to_prim_v_", chamber->name, chamber->close_cryo_to_prim_v);
		create_request(&ws->request_queue, chamber, "req_open_cryo_vent_v_", chamber->name, chamber->open_cryo_vent_v);
		create_request(&ws->request_queue, chamber, "req_close_cryo_vent_v_", chamber->name, chamber->close_cryo_vent_v);
		create_request(&ws->request_queue, chamber, "req_start_cryo_", chamber->name, chamber->start_cryo);
		create_request(&ws->request_queue, chamber, "req_stop_cryo_", chamber->name, chamber->stop_cryo);
		if (chamber->create_requests != NULL) chamber->create_requests(chamber, &ws->request_queue);
		for (j=0; j<chamber->num_links; j++) {
			chamber_link = chamber->links[j];
			create_request(&ws->request_queue, chamber_link, "req_open_trans_valve_", chamber_link->name, chamber_link->open_valve);
			create_request(&ws->request_queue, chamber_link, "req_close_trans_valve_", chamber_link->name, chamber_link->close_valve);
		}
	}
	for (i=0; i<ws->num_pumps; i++) {
		pump = ws->pumps[i];
		create_request(&ws->request_queue, pump, "req_start_", pump->name, pump->start_pump);
		create_request(&ws->request_queue, pump, "req_stop_", pump->name, pump->stop_pump);
		create_request(&ws->request_queue, pump, "req_open_inlet_", pump->name, pump->open_inlet_pump);
		create_request(&ws->request_queue, pump, "req_close_inlet_", pump->name, pump->close_inlet_pump);
	}
}

void activate_request(struct workspace * ws) {
	bool found = false;
	bool param_found;
	int param_i;
	int i;
	struct request * request = ws->request_queue;

	// find colon separating request name from parameter
	i = 0;
	while (ws->request_string[i] != 0 && ws->request_string[i] != ':') i++;
	param_found = ws->request_string[i] == ':';
	param_i = i+1;
	ws->request_string[i] = 0;

	// Mark active the request corresponding to the received string
	while (request != NULL) {
		if (!strcmp(ws->request_string, request->name)) {
			request->active = true;
			pdebug("%s activated\n", request->name);
			found = true;
			if (param_found) {
				pdebug("request param found: %s\n", ws->request_string+param_i);
				request->param = strdup(ws->request_string+param_i);
			}
			break;
		}
		else request->active = 0;
		request = request->next;
	}
	if (!found) pdebug("%s not found\n", ws->request_string);
}


void print_requests(struct workspace * ws) {
	struct request * request = ws->request_queue;
	while (request != NULL) {
		pdebug("%s\n", request->name);
		request = request->next;
	}
}

void treat_requests(struct workspace * ws) {
	// Call action on active requests
	struct request * request = ws->request_queue;
	while (request != NULL) {
		if (request->active) {
			pdebug("executing request: %s\n", request->name);
			request->func((void *) request->target, request->param);
			if (request->param != NULL) {
				free(request->param);
				request->param = NULL;
			}
			request->active = false;
		}
		request = request->next;
	}
}
