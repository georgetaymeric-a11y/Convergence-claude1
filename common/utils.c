/*
 * Copyright (c) 2019-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "utils.h"

void realloc_if_needed(char ** string, int * string_alloced, int nb_new_chars, int used_chars) {
	if (used_chars+nb_new_chars+1 > *string_alloced) {
		pdebug("%d needed, %d alloced", used_chars+nb_new_chars+1, *string_alloced);
		// 4 to give some margin
		*string_alloced = used_chars+nb_new_chars+1+4;
		pdebug(", so reallocing to %d\n", *string_alloced);
		*string = (char *) realloc(*string, *string_alloced);
	}
}

char bool_to_bit(char input, bool bit, char pos) {
	// Encodes bool in pos position of input char and returns resulting char
	if (bit) input |=   1UL << pos;
	else	 input &= ~(1UL << pos);
	return input;
}

bool bit_to_bool(char byte, char pos) {
	return (byte >> pos) & 0x01;
}

float frexpf10(float value, int * exponent) {
	float mantissa = 0;
	*exponent = 0;
	if (value != 0) {
		*exponent = (int) floorf(log10f(fabsf(value)));
		mantissa = value/powf(10, *exponent);
	}
	return mantissa;
}

pthread_t delayed_launch_async(void (* function)(void *), void * argument, time_t delay_sec, long delay_nsec, pthread_mutex_t * mutex) {
	struct delayed_launch * dl = (struct delayed_launch *) malloc(sizeof(struct delayed_launch));
	pthread_t thread;
	dl->function = function;
	dl->argument = argument;
	dl->req.tv_sec = delay_sec;
	dl->req.tv_nsec = delay_nsec;
	dl->mutex = mutex;
	pthread_create(&thread, NULL, delayed_launch, (void *) dl);
	pthread_detach(thread);
	return thread;
}

void * delayed_launch(void * workspace) {
	struct delayed_launch * ws = (struct delayed_launch *) workspace;
	if (ws->mutex != NULL) pthread_mutex_lock(ws->mutex);
	nanosleep(&ws->req, &ws->rem);
	ws->function(ws->argument);
	if (ws->mutex != NULL) pthread_mutex_unlock(ws->mutex);
	free(ws);
	return NULL;
}
