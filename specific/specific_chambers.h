/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef specific_chambers_h
#define specific_chambers_h

struct sputt_workspace {
	float vat_p;
	float vat_aperture;
	float vat_target_p;
	float vat_target_aperture;
	int8_t N2_v;
	int8_t Ar_v;
	int8_t O2_v;
	float water_flow_plasma_sources;
};


#endif /* specific_chambers_h */
