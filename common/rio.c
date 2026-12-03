/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "rio.h"

#define RIO_TIMEOUT 100000

struct rio_workspace * init_rio(const char * name, const char * rio_ip) {
	int res;
	struct rio_workspace * ws = (struct rio_workspace *) malloc(sizeof(struct rio_workspace));
	memset(ws, 0, sizeof(struct rio_workspace));
	ws->noconfig = true;
	ws->modbus_ws = init_modbus(name, UDP);
	res = new_modbus(ws->modbus_ws, rio_ip);
	if (res != 0) {
		free_modbus(ws->modbus_ws);
		free(ws);
		return NULL;
	}
	return ws;
}

void free_rio(struct rio_workspace * ws) {
	free_modbus(ws->modbus_ws);
	free_config_rio(ws);
	free(ws);
}

int check_config_rio(struct rio_workspace * ws) {
	int res;
	if (ws == NULL) return -1;
	if (ws->noconfig) {
		pdebug("rio: no config, trying to recover...\n");
		res = get_config_rio(ws);
		if (res < 0) return res;
		ws->noconfig = false;
	}
	return 0;
}

int connect_rio(struct rio_workspace * ws) {
	int res;
	res = connect_modbus(ws->modbus_ws);
	if (res < 0) return res;
	res = check_config_rio(ws);
	if (res < 0) return res;
	return 0;
}

int get_config_rio(struct rio_workspace * ws) {
	uint16_t buf[64];
	int i;
	int res;
	struct rio_slot * slot;
	struct rio_slot * slot_prev;
	uint16_t o_offset, i_offset;
	int nb_slots;

	if (ws == NULL) return -1;
	// read product codes of all slots and work out specs
	// IDEA: might be better to query each slot for size of input and output, offsets, ...
	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1110, 1, buf, RIO_TIMEOUT);
	if (res < 0 || buf[0] == 0) {
		pdebug("rio: error getting number of expansion slots\n");
		return -2;
	}
	nb_slots = buf[0];
	pdebug("rio: number of expansion slots: %d\n", nb_slots);
	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x110E, nb_slots+1, buf, RIO_TIMEOUT);
	if (res < 0 || buf[0] == 0) {
		pdebug("rio: error getting product codes\n");
		return -3;
	}
	pdebug("rio: detected NA-%04x\n", buf[0]);
	o_offset = 0;
	i_offset = 0;
	slot_prev = NULL;
	// scan all slots. skip first (i.e. controller)
	for (i=1; i<nb_slots+1; i++) {
		if (buf[i] == 0) break;
		slot = (struct rio_slot *) malloc(sizeof(struct rio_slot));
		memset(slot, 0, sizeof(struct rio_slot));
		slot->pcode = buf[i];
		slot->nb_data = slot->pcode&0x000f;
		if ((slot->pcode&0xf000) <= 0x2000) {
			slot->type = digital;
			slot->bits_per_datum = 1;
		} else {
			slot->type = analog;
			slot->bits_per_datum = 16;
		}
		if ((slot->pcode&0x1000) == 0) {
			slot->direction = output;
			slot->offset = o_offset;
			o_offset += slot->nb_data*slot->bits_per_datum;
		} else {
			slot->direction = input;
			slot->offset = i_offset;
			i_offset += slot->nb_data*slot->bits_per_datum;
		}
		slot->next = NULL;
		if (i==1) ws->first_slot = slot;
		else slot_prev->next = slot;
		slot_prev = slot;
	}
	i = 0;
	slot = ws->first_slot;
	while (slot != NULL) {
		pdebug("rio: slot %02d: %04x ", i, slot->pcode);
		if (slot->type == digital) pdebug_bare("digital x%d ", slot->nb_data);
		else pdebug_bare("analog  x%d ", slot->nb_data);
		if (slot->direction == output) pdebug_bare("output, ");
		else pdebug_bare("input,  ");
		pdebug_bare("offset %d, ", slot->offset);
		pdebug_bare("bits/datum %d\n", slot->bits_per_datum);
		slot = slot->next;
		i++;
	}

	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1102, 1, buf, RIO_TIMEOUT);
	if (res < 0) return -4;
	ws->start_input_word_map = buf[0];
	pdebug("rio: start address of input word map 0x%04x\n", ws->start_input_word_map);

	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1104, 1, buf, RIO_TIMEOUT);
	if (res < 0) return -5;
	ws->size_input_word_map = buf[0];
	pdebug("rio: size of input word map 0x%04x\n", ws->size_input_word_map);

	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1103, 1, buf, RIO_TIMEOUT);
	if (res < 0) return -6;
	ws->start_output_word_map = buf[0];
	pdebug("rio: start address of output word map 0x%04x\n", ws->start_output_word_map);

	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1105, 1, buf, RIO_TIMEOUT);
	if (res < 0) return -7;
	ws->size_output_word_map = buf[0];
	pdebug("rio: size of output word map 0x%04x\n", ws->size_output_word_map);

	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1106, 1, buf, RIO_TIMEOUT);
	if (res < 0) return -8;
	ws->start_input_bit_map = buf[0];
	pdebug("rio: start address of input bit map 0x%04x\n", ws->start_input_bit_map);

	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1108, 1, buf, RIO_TIMEOUT);
	if (res < 0) return -8;
	ws->size_input_bit_map = buf[0];
	pdebug("rio: size of input bit map 0x%04x\n", ws->size_input_bit_map);

	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1107, 1, buf, RIO_TIMEOUT);
	if (res < 0) return -9;
	ws->start_output_bit_map = buf[0];
	pdebug("rio: start address of output bit map 0x%04x\n", ws->start_output_bit_map);

	res = read_input_registers_0x04_modbus(ws->modbus_ws, 0x1109, 1, buf, RIO_TIMEOUT);
	if (res < 0) return -10;
	ws->size_output_bit_map = buf[0];
	pdebug("rio: size of output bit map 0x%04x\n", ws->size_output_bit_map);

	return 0;
}

void free_config_rio(struct rio_workspace * ws) {
	struct rio_slot * slot;
	struct rio_slot * slot_prev;
	int i;
	slot = ws->first_slot;
	for (i=1; i<64; i++) {
		slot_prev = slot;
		if (slot != NULL) {
			slot = slot->next;
			free(slot_prev);
			slot_prev = NULL;
		}
	}
}

int get_all_data_rio(struct rio_workspace * ws) {
	int res;
	//int i;

	res = check_config_rio(ws);
	if (res < 0) return res;

	//pdebug("rio: getting rio input data\n");
	res = read_input_registers_0x04_modbus(ws->modbus_ws, ws->start_input_word_map, ws->size_input_word_map, ws->input, RIO_TIMEOUT);
	if (res < 0) return -2;

	/*pdebug("input:\n");
	for (i=0; i<RIO_STATUS_WORD_SIZE; i++) {
		pdebug("%04x, ", ws->input[i]);
	}
	pdebug("\n");*/

	//pdebug("rio: getting rio output data\n");
	res = read_registers_0x03_modbus(ws->modbus_ws, ws->start_output_word_map, ws->size_output_word_map, ws->output, RIO_TIMEOUT);
	if (res < 0) return -3;

	/*pdebug("output:\n");
	for (i=0; i<RIO_STATUS_WORD_SIZE; i++) {
		pdebug("%04x, ", ws->output[i]);
	}
	pdebug("\n");*/

	return 0;
}

int get_address(struct rio_workspace * ws, int slot_nb, int datum_nb, struct rio_slot ** slot, uint16_t * word_i, uint16_t * nb_words, uint16_t * inner_offset, uint16_t ** selectors) {
	uint16_t bit;
	int res, i;

	res = check_config_rio(ws);
	if (res < 0) return res;

	*slot = ws->first_slot;
	for (i=0; i<slot_nb && *slot!=NULL; i++) *slot = (*slot)->next;
	if (*slot == NULL) return -3;
	//pdebug("rio: get_address: selected %04x %s %s slot with %d datums\n", (*slot)->pcode, (*slot)->type==digital?"digital":"analog", (*slot)->direction==input?"input":"output", (*slot)->nb_data);
	//pdebug("rio: get_address: bits_per_datum=%d, offset=%d, slot_nb=%d, datum_nb=%d\n", (*slot)->bits_per_datum, (*slot)->offset, slot_nb, datum_nb);

	*word_i = ((*slot)->offset + datum_nb*(*slot)->bits_per_datum)/16;
	*inner_offset = ((*slot)->offset + datum_nb*(*slot)->bits_per_datum)%16;
	*nb_words = (*inner_offset + (*slot)->bits_per_datum)/16 + (((*inner_offset + (*slot)->bits_per_datum)%16)?1:0);
	if ((*word_i + *inner_offset?1:0) > RIO_STATUS_WORD_SIZE) return -4;

	//pdebug("rio: get_address: word_i=%d, inner_offset=%d, nb_words=%d\n", *word_i, *inner_offset, *nb_words);

	*selectors = malloc(*nb_words*sizeof(uint16_t));
	memset(*selectors, 0, *nb_words*sizeof(uint16_t));
	for (i=0; i<(*slot)->bits_per_datum; i++) {
		bit = *inner_offset + i;
		(*selectors)[bit/16] |= 1<<(bit%16);
	}
/*
	printf("selectors: ");
	for (i=0; i<*nb_words; i++) {
		printf("0x%04x (", (*selectors)[i]);
		int j;
		for (j=0; j<16; j++) {
			printf("%d", ((*selectors)[i]>>j)&1);
		}
		printf("), ");
	}
	printf("\n");
*/
	return 0;
}

int set_bit_rio(struct rio_workspace * ws, bool bit, int slot_nb, int datum_nb) {
	struct rio_slot * slot;
	int i;
	uint16_t address;
	uint16_t value;
	int res;

	res = check_config_rio(ws);
	if (res < 0) return res;

	slot = ws->first_slot;
	for (i=0; i<slot_nb && slot!=NULL; i++) slot = slot->next;
	if (slot == NULL) return -3;
	//pdebug("selected %04x %s %s slot with %d datums\n", slot->pcode, (slot->type==digital)?"digital":"analog", (slot->direction==input)?"input":"output", slot->nb_data);
	if (slot->direction == input) return -4;

	address = ws->start_output_bit_map + (slot->offset + datum_nb*slot->bits_per_datum);
	pdebug("rio: setting bit %d at address 0x%04x\n", bit, address);
	value = bit?0xff00:0x0000;
	res = write_bit_0x05_modbus(ws->modbus_ws, address, 1, &value, RIO_TIMEOUT);
	if (res < 0) return -5;
	return 0;
}

int set_word_rio(struct rio_workspace * ws, uint16_t word, int slot_nb, int datum_nb) {
	struct rio_slot * slot;
	int i;
	uint16_t word_i, nb_words, inner_offset;
	uint16_t * selectors;
	uint16_t * tmp;
	int res;

	res = get_address(ws, slot_nb, datum_nb, &slot, &word_i, &nb_words, &inner_offset, &selectors);
	if (res < 0) return -1;

	if (slot->direction == input) {
		free(selectors);
		return -2;
	}

	pdebug("rio: setting rio word 0x%04x 0b", word);
	for (i=0; i<16; i++) pdebug_bare("%d", (word>>(16-i-1)&1));
	pdebug_bare("\n");


	tmp = (uint16_t *) malloc(nb_words*sizeof(uint16_t));
	memset(tmp, 0, nb_words*sizeof(uint16_t));

	if (inner_offset != 0) {
		// we need current data and overwrite only new data
		res = read_registers_0x03_modbus(ws->modbus_ws, ws->start_output_word_map + word_i, nb_words, tmp, RIO_TIMEOUT);
		if (res < 0) {
			free(selectors);
			free(tmp);
			return -3;
		}
	}

	for (i=0; i<nb_words; i++) {
		// clear old bits
		tmp[i] &= ~selectors[i];
		// set new bits
		tmp[i] |= ((((uint32_t) word << inner_offset) >> 16*i)) & selectors[i];
	}

	res = write_registers_0x10_modbus(ws->modbus_ws, ws->start_output_word_map + word_i, nb_words, tmp, RIO_TIMEOUT);
	if (res < 0) {
		free(selectors);
		free(tmp);
		return -5;
	}
	free(selectors);
	free(tmp);
	return 0;
}

int select_datum_rio(struct rio_workspace * ws, int slot_nb, int datum_nb, uint16_t * datum) {
	struct rio_slot * slot;
	int i;
	uint16_t word_i, nb_words, inner_offset;
	uint16_t * selectors;
	uint16_t * data;
	uint32_t datum32;
	int res;

	res = get_address(ws, slot_nb, datum_nb, &slot, &word_i, &nb_words, &inner_offset, &selectors);
	if (res < 0) return -1;

	if (slot->direction == output) data = ws->output;
	else data = ws->input;

	datum32 = 0;
	for (i=0; i<nb_words; i++) {
		//pdebug("rio: data[%d]=%04x, selectors[%d]=%04x, (data[%d]&selectors[%d])<<(%d*16)=%04x\n", word_i+i, data[word_i+i], i, selectors[i], word_i+i, i, i, (data[word_i+i]&selectors[i])<<(i*16));
		datum32 |= (data[word_i+i]&selectors[i])<<(i*16);
	}
	*datum = datum32 >> inner_offset;
	//pdebug("datum32=0x%08x, datum=0x%04x\n\n", datum32, *datum);

	free(selectors);
	return 0;
}
