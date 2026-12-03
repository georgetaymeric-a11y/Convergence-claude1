/*
 * Copyright (c) 2019-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef DEBUGGING_H
#define DEBUGGING_H

#include <sys/time.h>
#include <stdio.h>
#include <stdarg.h>

void pdebug(const char *, ...);
void pdebug_bare(const char *, ...);

#endif // DEBUGGING_H
