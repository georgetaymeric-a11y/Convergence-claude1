/*
 * Copyright (c) 2019-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef controller_h
#define controller_h

#include "../common/convergence.h"

#define SKIP_BANS 0

struct controller_workspace {
	struct workspace * ws;
	struct vat_workspace * vat_ws;
	struct rio_workspace * rio1_ws;
	struct rio_workspace * rio2_ws;
	struct pfeiffer_workspace * pfeiffer_ws;
	struct airdist_workspace * airdist_ws;
	struct cryotemp_workspace * cryotemp_ws;
	struct comms_s_workspace * tcp_server;
	struct comms_workspace * udp;
};

#endif /* controller_h */
