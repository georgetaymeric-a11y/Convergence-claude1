/*
 * Copyright (c) 2021-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef DEBUGGING_H
#define DEBUGGING_H

#include <sys/time.h>
#include <stdio.h>
#include <stdarg.h>

void pdebug(const char * fmt, ...) {
	struct timeval debugtime;
	va_list args;
	gettimeofday(&debugtime, NULL);
	printf("%ld.%06ld: ", (long int) debugtime.tv_sec, (long int) debugtime.tv_usec);
	va_start(args, fmt);
	vprintf(fmt, args);
	va_end(args);
}

void pdebug_bare(const char * fmt, ...) {
	va_list args;
	va_start(args, fmt);
	vprintf(fmt, args);
	va_end(args);
}

#endif // DEBUGGING_H
