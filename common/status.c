/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "convergence.h"

int write_status_datum(char ** status, int * alloced, void * datum, int size, int curr_pos, bool null_end) {
	// Write datum of size to status at curr_pos. size does not count the \0 char that is added when null_end is true
	// alloced points to the amount of memory allocated to status
	int i;
	char datum_char;
	// because of hard-coded limit of 255 bytes status length, no realloc needed
	//realloc_if_needed(status, alloced, size, curr_pos);
	for (i=0; i<size && i<*alloced-curr_pos; i++) {
		datum_char = ((char *) datum)[i];
		(*status)[curr_pos+i] = datum_char;
/*
		pdebug("writing at %d: 0x%02x, 0b" BYTE_TO_BINARY_PATTERN, curr_pos+i, datum_char, BYTE_TO_BINARY(datum_char));
		if ((datum_char>='a' && datum_char<='z') || datum_char=='_') {
			pdebug_bare(", %c", datum_char);
		}
		pdebug_bare("\n");
*/
	}
	if (null_end) {
		(*status)[curr_pos + i] = 0;
		i++;
	}
	return curr_pos + i;
}

int read_status_datum(char * status, int alloced, void * target, int size, int curr_pos, bool null_end) {
	// Read datum of status at curr_pos and write at target.
	// If null_end, and read until \0 char. In this case, size is the memory allocated to target
	// alloced is the amount of memory allocated to status
	int i;
	char datum_char;
	if (!null_end) {
		for (i=0; i<size; i++) {
			datum_char = status[curr_pos+i];
			((char *) target)[i] = datum_char;
/*
			pdebug("read at %d: 0x%08x, 0b"BYTE_TO_BINARY_PATTERN, curr_pos+i, datum_char, BYTE_TO_BINARY(datum_char));
			if ((datum_char>='a' && datum_char<='z') || datum_char=='_') {
				pdebug_bare(", %c\n", datum_char);
			} else pdebug_bare("\n");
*/
		}
	} else {
		i = 0;
		while (curr_pos+i<alloced && status[curr_pos+i]!=0 && i<size-1) {
			datum_char = status[curr_pos+i];
			((char *) target)[i] = datum_char;
/*
			pdebug("read at %d: 0x%08x, 0b"BYTE_TO_BINARY_PATTERN, curr_pos+i, datum_char, BYTE_TO_BINARY(datum_char));
			if ((datum_char>='a' && datum_char<='z') || datum_char=='_') {
				pdebug_bare(", %c\n", datum_char);
			} else pdebug_bare("\n");
*/
			i++;
		}
		((char *) target)[i] = 0;
		i++;
	}
	return curr_pos + i;
}

void build_status(struct workspace * ws) {
	// From variables in all structs, build a compact status message
	struct chamber * chamber;
	struct chamber_link * chamber_link;
	struct pump * pump;
	int i, j, k, m;
	char bools_as_bits;
	k = 0;
	for (i=0; i<ws->num_chambers; i++) {
		chamber = ws->chambers[i];
		// Name
		k = write_status_datum(&ws->status, &ws->status_alloced, (void *) chamber->name, strlen(chamber->name), k, true);
		// Valves
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->closed_cryo_to_prim_v, sizeof(chamber->closed_cryo_to_prim_v), k, false);
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->closed_cryo_vent_v, sizeof(chamber->closed_cryo_vent_v), k, false);
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->closed_to_prim_v, sizeof(chamber->closed_to_prim_v), k, false);
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->closed_to_cryo_v, sizeof(chamber->closed_to_cryo_v), k, false);
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->closed_vent_v, sizeof(chamber->closed_vent_v), k, false);
		// Booleans
		bools_as_bits = 0;
		m = 7;
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->closed_cryo_to_prim_v_on, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->closed_cryo_vent_v_on, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->closed_to_prim_v_on, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->closed_to_cryo_v_on, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->closed_vent_v_on, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->running_cryo, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->cryo_temp_on, m--);
		k = write_status_datum(&ws->status, &ws->status_alloced, &bools_as_bits, sizeof(bools_as_bits), k, false);
		bools_as_bits = 0;
		m = 7;
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->fr_p_on, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, chamber->cryo_pi_p_on, m--);
		k = write_status_datum(&ws->status, &ws->status_alloced, &bools_as_bits, sizeof(bools_as_bits), k, false);
		// Floats
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->cryo_temp, sizeof(chamber->cryo_temp), k, false);
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->fr_p, sizeof(chamber->fr_p), k, false);
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->cryo_pi_p, sizeof(chamber->cryo_pi_p), k, false);
		// Chamber specific
		if (chamber->specific_build_status != NULL) k = chamber->specific_build_status((void *) chamber, &ws->status, &ws->status_alloced, k);
		// Chamber links
		k = write_status_datum(&ws->status, &ws->status_alloced, &chamber->num_links, sizeof(chamber->num_links), k, false);
		for (j=0; j<chamber->num_links; j++) {
			chamber_link = chamber->links[j];
			// Name
			k = write_status_datum(&ws->status, &ws->status_alloced, (void *) chamber_link->name, strlen(chamber_link->name), k, true);
			// Valves
			k = write_status_datum(&ws->status, &ws->status_alloced, &chamber_link->closed_valve, sizeof(chamber_link->closed_valve), k, false);
			// Booleans
			bools_as_bits = 0;
			m = 7;
			bools_as_bits = bool_to_bit(bools_as_bits, chamber_link->closed_valve_on, m--);
			k = write_status_datum(&ws->status, &ws->status_alloced, &bools_as_bits, sizeof(bools_as_bits), k, false);
		}
	}
	for (i=0; i<ws->num_pumps; i++) {
		pump = ws->pumps[i];
		// Name
		k = write_status_datum(&ws->status, &ws->status_alloced, (void *) pump->name, strlen(pump->name), k, true);
		k = write_status_datum(&ws->status, &ws->status_alloced, &pump->closed_inlet_v, sizeof(pump->closed_inlet_v), k, false);
		// Booleans
		bools_as_bits = 0;
		m = 7;
		bools_as_bits = bool_to_bit(bools_as_bits, pump->running, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, pump->p_on, m--);
		bools_as_bits = bool_to_bit(bools_as_bits, pump->closed_inlet_v_on, m--);
		k = write_status_datum(&ws->status, &ws->status_alloced, &bools_as_bits, sizeof(bools_as_bits), k, false);
		// Floats
		k = write_status_datum(&ws->status, &ws->status_alloced, &pump->p, sizeof(pump->p), k, false);
		// Pump specific
		if (pump->specific_build_status != NULL) k = pump->specific_build_status((void *) pump, &ws->status, &ws->status_alloced, k);
	}
	ws->status_len = k;
}

void parse_status(struct workspace * ws) {
	// From the compact status message from build_status, fill in variables in all structs
	struct chamber * chamber;
	struct chamber_link * chamber_link;
	struct pump * pump;
	int i, j, k, m;
	char bools_as_bits;
	k = 0;
	for (i=0; i<ws->num_chambers; i++) {
		chamber = ws->chambers[i];
		// Name
		// name cannot be longer than the hard-coded status length
		if (chamber->name == NULL) chamber->name = (char *) malloc(STATUS_MAX_LENGTH);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) chamber->name, STATUS_MAX_LENGTH, k, true);
		// Valves
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->closed_cryo_to_prim_v, sizeof(chamber->closed_cryo_to_prim_v), k, false);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->closed_cryo_vent_v, sizeof(chamber->closed_cryo_vent_v), k, false);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->closed_to_prim_v, sizeof(chamber->closed_to_prim_v), k, false);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->closed_to_cryo_v, sizeof(chamber->closed_to_cryo_v), k, false);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->closed_vent_v, sizeof(chamber->closed_vent_v), k, false);
		// Booleans
		bools_as_bits = 0;
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &bools_as_bits, 1, k, false);
		m = 7;
		chamber->closed_cryo_to_prim_v_on = bit_to_bool(bools_as_bits, m--);
		chamber->closed_cryo_vent_v_on = bit_to_bool(bools_as_bits, m--);
		chamber->closed_to_prim_v_on = bit_to_bool(bools_as_bits, m--);
		chamber->closed_to_cryo_v_on = bit_to_bool(bools_as_bits, m--);
		chamber->closed_vent_v_on = bit_to_bool(bools_as_bits, m--);
		chamber->running_cryo = bit_to_bool(bools_as_bits, m--);
		chamber->cryo_temp_on = bit_to_bool(bools_as_bits, m--);
		bools_as_bits = 0;
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &bools_as_bits, 1, k, false);
		m = 7;
		chamber->fr_p_on = bit_to_bool(bools_as_bits, m--);
		chamber->cryo_pi_p_on = bit_to_bool(bools_as_bits, m--);
		// Floats
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->cryo_temp, sizeof(chamber->cryo_temp), k, false);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->fr_p, sizeof(chamber->fr_p), k, false);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->cryo_pi_p, sizeof(chamber->cryo_pi_p), k, false);
		// Chamber specific
		if (chamber->specific_parse_status != NULL) k = chamber->specific_parse_status((void *) chamber, ws->status, ws->status_alloced, k);
		// Chamber links
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber->num_links, sizeof(chamber->num_links), k, false);
		for (j=0; j<chamber->num_links; j++) {
			chamber_link = chamber->links[j];
			// Name
			// name cannot be longer than the hard-coded status length
			if (chamber_link->name == NULL) chamber_link->name = (char *) malloc(STATUS_MAX_LENGTH);
			k = read_status_datum(ws->status, ws->status_alloced, (void *) chamber_link->name, STATUS_MAX_LENGTH, k, true);
			// Valves
			k = read_status_datum(ws->status, ws->status_alloced, (void *) &chamber_link->closed_valve, sizeof(chamber_link->closed_valve), k, false);
			// Booleans
			bools_as_bits = 0;
			k = read_status_datum(ws->status, ws->status_alloced, (void *) &bools_as_bits, 1, k, false);
			m = 7;
			chamber_link->closed_valve_on = bit_to_bool(bools_as_bits, m--);
		}
	}
	for (i=0; i<ws->num_pumps; i++) {
		pump = ws->pumps[i];
		// Name
		// name cannot be longer than the hard-coded status length
		if (pump->name == NULL) pump->name = (char *) malloc(STATUS_MAX_LENGTH);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) pump->name, STATUS_MAX_LENGTH, k, true);
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &pump->closed_inlet_v, sizeof(pump->closed_inlet_v), k, false);
		// Booleans
		bools_as_bits = 0;
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &bools_as_bits, 1, k, false);
		m = 7;
		pump->running = bit_to_bool(bools_as_bits, m--);
		pump->p_on = bit_to_bool(bools_as_bits, m--);
		pump->closed_inlet_v_on = bit_to_bool(bools_as_bits, m--);
		// Floats
		k = read_status_datum(ws->status, ws->status_alloced, (void *) &pump->p, sizeof(pump->p), k, false);
		// Pump specific
		if (pump->specific_parse_status != NULL) k = pump->specific_parse_status((void *) pump, ws->status, ws->status_alloced, k);
	}
	ws->status_len = k;
}

int get_status(struct comms_s_workspace * socket, char * status, uint8_t * status_len) {
	char buf[STATUS_MAX_LENGTH];
	long bytes;
	bytes = recv_s_comms(socket, buf, STATUS_MAX_LENGTH, 10000000);
	//pdebug("controller: **********got %ld\n", bytes);
	// The first byte must correspond to the length of the datagram
	if (((char) bytes)-1 == buf[0]) {
		memcpy(status, buf+1, (unsigned long) bytes-1);
		*status_len = bytes-1;
	} else *status_len = 0;
	return bytes;
}

