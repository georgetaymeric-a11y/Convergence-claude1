/*
 * Copyright (c) 2019-2021 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "../controller/controller.h"

void simulate_fr_p(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	float * p = (float *) ds->data_target;
	if (chamber->running_cryo && !chamber->closed_to_cryo_v) {
		if (*p > 1e-8) *p *= 0.6;
	} else if (!chamber->closed_to_prim_v) {
		if (*p > 3e-2) *p *=0.6;
		else *p *= 1.4;
	} else if (*p < 1e3) *p *=1.4;
}

void simulate_cryo_temp(struct data_source * ds) {
	struct chamber * chamber = (struct chamber *) ds->target;
	if (chamber->running_cryo && chamber->cryo_temp>10) chamber->cryo_temp -= 5;
	else if (chamber->cryo_temp < 300) chamber->cryo_temp += 5;
}
