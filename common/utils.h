/*
 * Copyright (c) 2021-2021 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <pthread.h>

#include "debugging.h"

/* Conflict with Qt max
#define max(a,b) \
	({ \
	__typeof__ (a) _a = (a); \
	__typeof__ (b) _b = (b); \
	_a > _b ? _a : _b; \
	})
*/

struct delayed_launch {
	void (* function)(void *);
	void * argument;
	struct timespec req, rem;
	pthread_mutex_t * mutex;
};

void realloc_if_needed(char **, int *, int, int);
char bool_to_bit(char, bool, char);
bool bit_to_bool(char, char);
float frexpf10(float, int *);
pthread_t delayed_launch_async(void (*)(void *), void *, time_t, long, pthread_mutex_t *);
void * delayed_launch(void *);

#endif // UTILS_H
