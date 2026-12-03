/*
 * Copyright (c) 2021-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */


#include "../common/convergence.h"
#include "../common/comms.h"

#include <sys/time.h>

int main(int argc, char * argv[]) {
	int res;
	struct workspace * ws = create_workspace();
	struct comms_s_workspace * socket = init_s_comms(UDP, UDP_PORT);
	struct timeval t1, t2;
	int i;
	bool slow, only_p;
	setvbuf(stdout, NULL, _IONBF, 0);
	res = connect_s_comms(socket);
	if (res < 0) pdebug("controller: error connecting to controller port %d\n", UDP_PORT);
	create_components(ws);
	init_components(ws);
	slow = false;
	only_p = false;
	for (i=0; i<argc; i++) {
		if (!strcmp("--slow", argv[i])) slow = true;
		if (!strcmp("--only_p", argv[i])) only_p = true;
	}
	if (slow) gettimeofday(&t2, NULL);
	while (1) {
		get_status(socket, ws->status, &ws->status_len);
		parse_status(ws);
		if (slow) {
			gettimeofday(&t1, NULL);
			if (t1.tv_sec != t2.tv_sec) {
				if (only_p) dump_p(ws);
				else dump_ws(ws);
			}
			t2 = t1;
		} else {
			if (only_p) dump_p(ws);
			else dump_ws(ws);
		}
	}
}

