/*
 * Copyright (c) 2026-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include <stdio.h>
#include "motor.h"

int main() {
	struct motor_workspace * ws = init_motor("holder", "192.168.100.8");
	int res = auto_setup_motor(ws);
	if (res < 0) {
		printf("error on auto_setup\n");
		return 1;
	}
	return 0;
}
