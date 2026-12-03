/*
 * Copyright (c) 2022-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#include "client/client.h"

#include "common/states.h"

struct client_workspace * init_client() {
	struct workspace * ws;

	struct client_workspace * c_ws = (struct client_workspace *) malloc(sizeof(struct client_workspace));
	memset(c_ws, 0, sizeof(struct client_workspace));

	ws = create_workspace();

	c_ws->ws = ws;
	ws->specific = c_ws;

	pdebug("client: loading configuration...\n");
	ws->config = get_configuration(CONFIG_FILE);
	if (ws->config == NULL) exit(1);

	pdebug("client: creating components...\n");
	create_components(ws);

	pdebug("client: initializing components...\n");
	init_components(ws);

	pdebug("client: creating requests...\n");
	create_requests(ws);

	pdebug("client: creating data sources...\n");
	create_data_sources(ws);

	pdebug("client: initializing rio1...\n");
	c_ws->rio_ws = init_rio("rio1", get_string_value_config(ws->config, "rio1_ip"));

	pdebug("client: connecting rio1...\n");
	connect_rio(c_ws->rio_ws);

	pdebug("client: initializing MFCs...\n");
	//c_ws->N2_mfc_ws = init_mfc("N2", get_string_value_config(ws->config, "N2_mfc_ip"));
	c_ws->Ar_mfc_ws = init_mfc("Ar", get_string_value_config(ws->config, "Ar_mfc_ip"));
	//c_ws->O2_mfc_ws = init_mfc("O2", get_string_value_config(ws->config, "O2_mfc_ip"));

	pdebug("client: initializing controller communication...\n");
	c_ws->controller_ws = init_controllerclient(get_string_value_config(ws->config, "controller_ip"));
	connect_controllerclient(c_ws->controller_ws);

	pdebug("client: initializing shutter communication...\n");
	c_ws->shutterclient_ws = init_shutterclient(get_string_value_config(ws->config, "shutter_ip"), SHUTTER_LISTEN_PORT);

	c_ws->whclient_ws = init_whclient(ws->config);
	pdebug("client: initializing lift...\n");
	init_lift_whclient(c_ws->whclient_ws);
	pdebug("client: initializing robot...\n");
	init_robot_whclient(c_ws->whclient_ws);
	pdebug("client: initializing holder...\n");
	init_holder_whclient(c_ws->whclient_ws);

	for (int i=0; i<c_ws->ws->num_chambers; i++) {
		if (strcmp(c_ws->ws->chambers[i]->name, "sputt") == 0) {
			c_ws->sputt_spec_ws = c_ws->ws->chambers[i]->specific;
			break;
		}
	}

	c_ws->ppclient_ws = init_ppclient(c_ws, ws->config, &c_ws->sputt_spec_ws->water_flow_plasma_sources);
	c_ws->prclient_ws = init_prclient(c_ws->rio_ws, ws->config);

	c_ws->nb_sputt_sources = get_int_value_config(ws->config, "number_of_sources");
	c_ws->sputt_sources = (const char **) malloc(c_ws->nb_sputt_sources*sizeof(char *));
	char pattern_source_name[15] = "source_1_name";
	for (int i=0; i<c_ws->nb_sputt_sources; i++) {
		pattern_source_name[7] = '1' + i;
		c_ws->sputt_sources[i] = get_string_value_config(ws->config, pattern_source_name);
	}

	pdebug("client: initializing optris pyrometer...\n");
	c_ws->optris_ws = init_optris("pyro", get_string_value_config(ws->config, "pyro_ip"));
	launch_get_data_thread_optris(c_ws->optris_ws);

	create_data_source(&ws->data_sources, NULL, "temp_", "sputt", NULL, &c_ws->optris_ws->thread_temp);

	pdebug("client: initializing heat power supply...\n");
	c_ws->heat_ps_ws = init_heat_ps("heat_ps", get_string_value_config(ws->config, "heat_ps_ip"));
	set_voltage_protection_heat_ps(c_ws->heat_ps_ws, get_float_value_config(ws->config, "heat_ps_ovp"));
	set_current_heat_ps(c_ws->heat_ps_ws, get_float_value_config(ws->config, "heat_ps_current"));
	launch_get_data_thread_heat_ps(c_ws->heat_ps_ws);

	pdebug("client: initializing PID...\n");
	c_ws->pid_ws = init_pid(c_ws->heat_ps_ws, c_ws->optris_ws, 2000000000, get_float_value_config(ws->config, "pid_p"), get_float_value_config(ws->config, "pid_i"), get_float_value_config(ws->config, "pid_d"), get_float_value_config(ws->config, "pid_ramp"), get_float_value_config(ws->config, "pid_max_output_ramp"), get_float_value_config(ws->config, "pid_max_ramp_delta"), get_float_value_config(ws->config, "pid_max_temp"));

	pdebug("client: launching getting status thread...\n");
	launch_status_threads(ws);

	return c_ws;
}

int getChamber(struct client_workspace * c_ws, const char * chamber_name, struct chamber ** chamber) {
	for (int i=0; i<c_ws->ws->num_chambers; i++) {
		if (strcmp(c_ws->ws->chambers[i]->name, chamber_name) == 0) {
			*chamber = c_ws->ws->chambers[i];
			return 0;
		}
	}
	return -1;
}

int getPump(struct client_workspace * c_ws, const char * pump_name, struct pump ** pump) {
	for (int i=0; i<c_ws->ws->num_pumps; i++) {
		if (strcmp(c_ws->ws->pumps[i]->name, pump_name) == 0) {
			*pump = c_ws->ws->pumps[i];
			return 0;
		}
	}
	return -1;
}

int getPressureChamber(struct client_workspace * c_ws, const char * chamber_name, float * pressure) {
	struct chamber * chamber;
	int res;
	res = getChamber(c_ws, chamber_name, &chamber);
	if (res < 0) return -1;
	//TODO check _on variable to see if error bit is set
	*pressure = chamber->fr_p;
	return 0;
}

int getPressureCryo(struct client_workspace * c_ws, const char * chamber_name, float * pressure) {
	struct chamber * chamber;
	int res;
	res = getChamber(c_ws, chamber_name, &chamber);
	if (res < 0) return -1;
	//TODO check _on variable to see if error bit is set
	*pressure = chamber->cryo_pi_p;
	return 0;
}

int getPressurePump(struct client_workspace * c_ws, const char * pump_name, float * pressure) {
	struct pump * pump;
	int res;
	res = getPump(c_ws, pump_name, &pump);
	if (res < 0) return -1;
	//TODO check _on variable to see if error bit is set
	*pressure = pump->p;
	return 0;
}

void * getControllerStatusThread(void * workspace) {
	struct workspace * ws = (struct workspace *) workspace;
	struct client_workspace * c_ws = (struct client_workspace *) ws->specific;
	int res = -1;
	//TODO: if not new data for too long, show alert on UI
	while (1) {
		res = get_status(c_ws->controller_ws->status_socket, ws->status, &ws->status_len);
		if (res > 0) {
			parse_status(ws);
			//dump_ws(ws);
			c_ws->new_controller_data++;
		}
	}
}

void * getRIOStatusThread(void * workspace) {
	struct workspace * ws = (struct workspace *) workspace;
	struct client_workspace * c_ws = (struct client_workspace *) ws->specific;
	//TODO: if not new data for too long, show alert on UI
	while (1) {
		get_all_data_rio(c_ws->rio_ws);
		c_ws->new_rio_data++;
		set_readings_ppclient(c_ws->ppclient_ws);
		set_relays_prclient(c_ws->prclient_ws);
		nanosleep((const struct timespec[]){{0, 200000000}}, NULL);
	}
}

void * getMFCStatusThread(void * workspace) {
	struct workspace * ws = (struct workspace *) workspace;
	struct client_workspace * c_ws = (struct client_workspace *) ws->specific;
	//TODO: if not new data for too long, show alert on UI
	while (1) {
		//get_flow_mfc(c_ws->N2_mfc_ws, &c_ws->N2_flow);
		//get_flow_sp_mfc(c_ws->N2_mfc_ws, &c_ws->N2_mfc_flow_sp);
		//get_temp_mfc(c_ws->N2_mfc_ws, &c_ws->N2_mfc_temp);
		get_flow_mfc(c_ws->Ar_mfc_ws, &c_ws->Ar_mfc_flow);
		get_flow_sp_mfc(c_ws->Ar_mfc_ws, &c_ws->Ar_mfc_flow_sp);
		get_temp_mfc(c_ws->Ar_mfc_ws, &c_ws->Ar_mfc_temp);
		//get_flow_mfc(c_ws->O2_mfc_ws, &c_ws->O2_flow);
		//get_flow_sp_mfc(c_ws->O2_mfc_ws, &c_ws->O2_mfc_flow_sp);
		//get_temp_mfc(c_ws->O2_mfc_ws, &c_ws->O2_mfc_temp);
		c_ws->new_mfc_data++;
		nanosleep((const struct timespec[]){{0, 200000000}}, NULL);
	}
}

void launch_status_threads(struct workspace * ws) {
	int res;
	pthread_t t;

	ws->status_alloced = STATUS_MAX_LENGTH;
	if (ws->status == NULL) ws->status = (char *) malloc(ws->status_alloced);
	ws->status_len = 0;

	res = pthread_create(&t, NULL, getControllerStatusThread, (void *) ws);
	if (res < 0) {
		perror("client: pthread_create getControllerStatusThread");
		exit(1);
	}
	pthread_detach(t);

	res = pthread_create(&t, NULL, getRIOStatusThread, (void *) ws);
	if (res < 0) {
		perror("client: pthread_create getRIOStatusThread");
		exit(1);
	}
	pthread_detach(t);

	res = pthread_create(&t, NULL, getMFCStatusThread, (void *) ws);
	if (res < 0) {
		perror("client: pthread_create getMFCStatusThread");
		exit(1);
	}
	pthread_detach(t);

}

static bool boolRequest(struct client_workspace * c_ws, const char * func_name, char choice, const char * req_choice_false, const char * req_choice_true) {
	pdebug("client: %s close / stop:%d\n", func_name, choice);
	if (!choice) return send_command_controllerclient(c_ws->controller_ws, req_choice_false, NULL)>=0;
	else return send_command_controllerclient(c_ws->controller_ws, req_choice_true, NULL)>=0;
}

bool primValveChangeState(struct client_workspace * c_ws, const char * chamber_name, char close, void * param __attribute__((unused))) {
	if (!strcmp(chamber_name, "ll"))	return boolRequest(c_ws, "llToPrimValveChangeState", close, "req_open_to_prim_v_ll", "req_close_to_prim_v_ll");
	if (!strcmp(chamber_name, "robot"))	return boolRequest(c_ws, "robotToPrimValveChangeState", close, "req_open_to_prim_v_robot", "req_close_to_prim_v_robot");
	if (!strcmp(chamber_name, "sputt"))	return boolRequest(c_ws, "sputtToPrimValveChangeState", close, "req_open_to_prim_v_sputt", "req_close_to_prim_v_sputt");
	exit(1);
}

bool cryoPrimValveChangeState(struct client_workspace * c_ws, const char * chamber_name, char close, void * param __attribute__((unused))) {
	if (!strcmp(chamber_name, "ll"))	return boolRequest(c_ws, "llCryoToPrimValveChangeState", close, "req_open_cryo_to_prim_v_ll", "req_close_cryo_to_prim_v_ll");
	if (!strcmp(chamber_name, "robot"))	return boolRequest(c_ws, "robotCryoToPrimValveChangeState", close, "req_open_cryo_to_prim_v_robot", "req_close_cryo_to_prim_v_robot");
	if (!strcmp(chamber_name, "sputt"))	return boolRequest(c_ws, "sputtCryoToPrimValveChangeState", close, "req_open_cryo_to_prim_v_sputt", "req_close_cryo_to_prim_v_sputt");
	exit(1);
}

bool cryoValveChangeState(struct client_workspace * c_ws, const char * chamber_name, char close, void * param __attribute__((unused))) {
	if (!strcmp(chamber_name, "ll"))	return boolRequest(c_ws, "llToCryoValveChangeState", close, "req_open_to_cryo_v_ll", "req_close_to_cryo_v_ll");
	if (!strcmp(chamber_name, "robot"))	return boolRequest(c_ws, "robotToCryoValveChangeState", close, "req_open_to_cryo_v_robot", "req_close_to_cryo_v_robot");
	if (!strcmp(chamber_name, "sputt"))	return boolRequest(c_ws, "sputtToCryoValveChangeState", close, "req_open_to_cryo_v_sputt", "req_close_to_cryo_v_sputt");
	exit(1);
}

bool ventValveChangeState(struct client_workspace * c_ws, const char * chamber_name, char close, void * param __attribute__((unused))) {
	if (!strcmp(chamber_name, "ll"))	return boolRequest(c_ws, "llVentValveChangeState", close, "req_open_vent_v_ll", "req_close_vent_v_ll");
	if (!strcmp(chamber_name, "robot"))	return boolRequest(c_ws, "robotVentValveChangeState", close, "req_open_vent_v_robot", "req_close_vent_v_robot");
	if (!strcmp(chamber_name, "sputt"))	return boolRequest(c_ws, "sputtVentValveChangeState", close, "req_open_vent_v_sputt", "req_close_vent_v_sputt");
	exit(1);
}

bool cryoVentValveChangeState(struct client_workspace * c_ws, const char * chamber_name, char close, void * param __attribute__((unused))) {
	if (!strcmp(chamber_name, "ll"))	return boolRequest(c_ws, "llCryoVentValveChangeState", close, "req_open_cryo_vent_v_ll", "req_close_cryo_vent_v_ll");
	if (!strcmp(chamber_name, "robot"))	return boolRequest(c_ws, "robotCryoVentValveChangeState", close, "req_open_cryo_vent_v_robot", "req_close_cryo_vent_v_robot");
	if (!strcmp(chamber_name, "sputt"))	return boolRequest(c_ws, "sputtCryoVentValveChangeState", close, "req_open_cryo_vent_v_sputt", "req_close_cryo_vent_v_sputt");
	exit(1);
}

bool cryoPumpChangeState(struct client_workspace * c_ws, const char * chamber_name, char stop, void * param __attribute__((unused))) {
	if (!strcmp(chamber_name, "ll"))	return boolRequest(c_ws, "llCryoPumpChangeState", stop, "req_start_cryo_ll", "req_stop_cryo_ll");
	if (!strcmp(chamber_name, "robot"))	return boolRequest(c_ws, "robotCryoPumpChangeState", stop, "req_start_cryo_robot", "req_stop_cryo_robot");
	if (!strcmp(chamber_name, "sputt"))	return boolRequest(c_ws, "sputtCryoPumpChangeState", stop, "req_start_cryo_sputt", "req_stop_cryo_sputt");
	exit(1);
}

bool systemToPrimPumpValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "systemToPrimPumpValveChangeState", close, "req_open_inlet_prim", "req_close_inlet_prim");
}

bool primPumpChangeState(struct client_workspace * c_ws, char stop, void * param __attribute__((unused))) {
	pdebug("client: primPumpChangeState %d\n", stop);
	if (!stop) return send_command_controllerclient(c_ws->controller_ws, "req_start_prim", NULL)>=0;
	else return send_command_controllerclient(c_ws->controller_ws, "req_stop_prim", NULL)>=0;
}

bool cryoCompressorChangeState(struct client_workspace * c_ws, char state, void * param __attribute__((unused))) {
	pdebug("client: cryoCompressorChangeState %d\n", state);
	if (!state) return send_command_controllerclient(c_ws->controller_ws, "req_start_cryo_compressor", NULL)>=0;
	else return send_command_controllerclient(c_ws->controller_ws, "req_stop_cryo_compressor", NULL)>=0;
}

bool primGaugeChangeState(struct client_workspace * c_ws, char state, void * param __attribute__((unused))) {
	pdebug("client: primGaugeChangeState %d\n", state);
	return true;
}

bool llGaugeChangeState(struct client_workspace * c_ws, char state, void * param __attribute__((unused))) {
	pdebug("client: llGaugeChangeState %d\n", state);
	return true;
}

bool llToCryoValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoValveChangeState(c_ws, "ll", close, param);
}

bool llCryoPumpChangeState(struct client_workspace * c_ws, char stop, void * param) {
	return cryoPumpChangeState(c_ws, "ll", stop, param);
}

bool llCryoToPrimValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoPrimValveChangeState(c_ws, "ll", close, param);
}

bool llToPrimValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return primValveChangeState(c_ws, "ll", close, param);
}

bool llVentValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "llVentValveChangeState", close, "req_open_vent_v_ll", "req_close_vent_v_ll");
}

bool llCryoGaugeChangeState(struct client_workspace * c_ws, char state, void * param __attribute__((unused))) {
	pdebug("client: llCryoGaugeChangeState %d\n", state);
	return true;
}

bool llCryoVentValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoVentValveChangeState(c_ws, "ll", close, param);
}

bool llToRobotValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "llToRobotValveChangeState", close, "req_open_trans_valve_ll_robot", "req_close_trans_valve_ll_robot");
}

enum target_type {chamber_target, cryo_target};

int check_valve_state(uint8_t * valve, enum component_states state_check, unsigned int timeout) {
	unsigned int i = 0;
	while (*valve != (uint8_t) state_check) {
		if (i > timeout) return -1;
		sleep(1);
		i++;
	}
	return 0;
}

void stopPrimaryPumping(struct client_workspace * c_ws, const char * chamber_name, enum target_type target_type) {
	struct chamber * chamber;
	int res;

	res = getChamber(c_ws, chamber_name, &chamber);
	if (res < 0) return;

	// if primary pumping valve not closed and vent closed
	if (target_type == chamber_target) {
		if (chamber->closed_to_prim_v != state_off && chamber->closed_vent_v == state_off) {
			// close primary pumping
			primValveChangeState(c_ws, chamber_name, true, NULL);
			// TODO: set config parameter for timeout
			if (check_valve_state(&chamber->closed_to_prim_v, state_off, 20) < 0) return;
		}
	} else if (target_type == cryo_target) {
		if (chamber->closed_cryo_to_prim_v != state_off && chamber->closed_cryo_vent_v == state_off) {
			// close primary pumping
			cryoPrimValveChangeState(c_ws, chamber_name, true, NULL);
			// TODO: set config parameter for timeout
			if (check_valve_state(&chamber->closed_cryo_to_prim_v, state_off, 20) < 0) return;
		}
	} else {
		pdebug("invalid target_type\n");
		exit(1);
	}
}

void stopVenting(struct client_workspace * c_ws, const char * chamber_name, enum target_type target_type) {
	struct chamber * chamber;
	int res;

	res = getChamber(c_ws, chamber_name, &chamber);
	if (res < 0) return;

	// if primary pumping valve not closed and vent not closed
	if (target_type == chamber_target) {
		if (chamber->closed_to_prim_v != state_off && chamber->closed_vent_v != state_off) {
			// close vent
			ventValveChangeState(c_ws, chamber_name, true, NULL);
			// TODO: set config parameter for timeout
			if (check_valve_state(&chamber->closed_vent_v, state_off, 20) < 0) return;
			// close primary pumping
			primValveChangeState(c_ws, chamber_name, true, NULL);
			// TODO: set config parameter for timeout
			if (check_valve_state(&chamber->closed_to_prim_v, state_off, 20) < 0) return;
		}
	} else if (target_type == cryo_target) {
		if (chamber->closed_cryo_to_prim_v != state_off && chamber->closed_cryo_vent_v != state_off) {
			// close vent
			cryoVentValveChangeState(c_ws, chamber_name, true, NULL);
			// TODO: set config parameter for timeout
			if (check_valve_state(&chamber->closed_cryo_vent_v, state_off, 20) < 0) return;
			// close primary pumping
			cryoPrimValveChangeState(c_ws, chamber_name, true, NULL);
			// TODO: set config parameter for timeout
			if (check_valve_state(&chamber->closed_cryo_to_prim_v, state_off, 20) < 0) return;
		}
	} else {
		pdebug("invalid target_type\n");
		exit(1);
	}
}

void vent(struct client_workspace * c_ws, const char * chamber_name, enum target_type target_type) {
	struct chamber * chamber;
	int res = getChamber(c_ws, chamber_name, &chamber);
	if (res < 0) return;

	stopPrimaryPumping(c_ws, "ll", chamber_target);
	stopPrimaryPumping(c_ws, "robot", chamber_target);
	stopPrimaryPumping(c_ws, "sputt", chamber_target);
	stopPrimaryPumping(c_ws, "ll", cryo_target);
	stopPrimaryPumping(c_ws, "robot", cryo_target);
	stopPrimaryPumping(c_ws, "sputt", cryo_target);

	// close primary pump inlet
	systemToPrimPumpValveChangeState(c_ws, true, NULL);
	// TODO: set config parameter for timeout
	if (check_valve_state(&c_ws->ws->pumps[0]->closed_inlet_v, state_off, 20) < 0) return;
/*
	// close primary pumping valve
	primValveChangeState(c_ws, chamber_name, true, NULL);
	//TODO check valve closed
*/
	sleep(3);

	if (target_type == chamber_target) {
		// close cryo pumping valve
		cryoValveChangeState(c_ws, chamber_name, true, NULL);
		// TODO: set config parameter for timeout
		if (check_valve_state(&chamber->closed_to_cryo_v, state_off, 20) < 0) return;
		// open vent
		ventValveChangeState(c_ws, chamber_name, false, NULL);
		// TODO: set config parameter for timeout
		if (check_valve_state(&chamber->closed_vent_v, state_on, 20) < 0) return;
		sleep(1);
		// open primary pumping valve of chamber to access the overpressure valve
		primValveChangeState(c_ws, chamber_name, false, NULL);
		// TODO: set config parameter for timeout
		if (check_valve_state(&chamber->closed_to_prim_v, state_on, 20) < 0) return;
	} else if (target_type == cryo_target) {
		// open vent
		cryoVentValveChangeState(c_ws, chamber_name, false, NULL);
		// TODO: set config parameter for timeout
		if (check_valve_state(&chamber->closed_cryo_vent_v, state_on, 20) < 0) return;
		sleep(1);
		// open primary pumping valve of chamber to access the overpressure valve
		cryoPrimValveChangeState(c_ws, chamber_name, false, NULL);
		// TODO: set config parameter for timeout
		if (check_valve_state(&chamber->closed_cryo_to_prim_v, state_on, 20) < 0) return;
	} else {
		pdebug("invalid target_type\n");
		exit(1);
	}
}

void llVent(struct client_workspace * c_ws) {
	vent(c_ws, "ll", chamber_target);
}

void robotVent(struct client_workspace * c_ws) {
	vent(c_ws, "robot", chamber_target);
}

void sputtVent(struct client_workspace * c_ws) {
	vent(c_ws, "sputt", chamber_target);
}

int preparePrimCircuit(struct client_workspace * c_ws, const char * chamber_name, struct pump * prim_pump, int (*getPressureToPrepare)(struct client_workspace *, const char *, float *)) {
	float p_chamber, p_pump;
	int res;
	int i;

	res = getPressureToPrepare(c_ws, chamber_name, &p_chamber);
	if (res < 0) return -1;
	res = getPressurePump(c_ws, prim_pump->name, &p_pump);
	if (res < 0) return -1;

	i = 0;
	while (p_pump > p_chamber) {
		if (i == 0) {
			// we must pump primary
			systemToPrimPumpValveChangeState(c_ws, false, NULL);
			// TODO: set config parameter for timeout
			if (check_valve_state(&c_ws->ws->pumps[0]->closed_inlet_v, state_on, 20) < 0) return -1;
		}
		// if pump circuit not low enough, wait with timeout
		// TODO: set config parameter for timeout
		if (i > 300) {
			systemToPrimPumpValveChangeState(c_ws, true, NULL);
			return -1;
		}
		sleep(1);

		res = getPressureToPrepare(c_ws, chamber_name, &p_chamber);
		if (res < 0) return -1;
		res = getPressurePump(c_ws, prim_pump->name, &p_pump);
		if (res < 0) return -1;

		i++;
	}
	return 0;
}

void pumpDown(struct client_workspace * c_ws, const char * chamber_name) {
	float p_chamber, p_cryo;
	struct chamber * chamber;
	struct pump * prim_pump;
	int res;
	int i;

	res = getChamber(c_ws, chamber_name, &chamber);
	if (res < 0) return;

	res = getPump(c_ws, "prim", &prim_pump);
	if (res < 0) return;

	if (chamber->running_cryo == 0) return;
	if (chamber->cryo_temp > 20) return;

	stopVenting(c_ws, "ll", chamber_target);
	stopVenting(c_ws, "robot", chamber_target);
	stopVenting(c_ws, "sputt", chamber_target);
	stopVenting(c_ws, "ll", cryo_target);
	stopVenting(c_ws, "robot", cryo_target);
	stopVenting(c_ws, "sputt", cryo_target);

	sleep(1);

	res = getPressureChamber(c_ws, chamber->name, &p_chamber);
	if (res < 0) return;

	i = 0;
	while (p_chamber > 2e-2) {
		if (i == 0) {
			res = preparePrimCircuit(c_ws, chamber->name, prim_pump, getPressureChamber);
			if (res < 0) return;

			// open primary pumping valve
			primValveChangeState(c_ws, chamber->name, false, NULL);
			// TODO: set config parameter for timeout
			if (check_valve_state(&chamber->closed_to_prim_v, state_on, 20) < 0) return;
		}
		// pump until threshold, with timeout
		// TODO: set config parameter for timeout
		if (i > 300) {
			primValveChangeState(c_ws, chamber->name, true, NULL);
			return;
		}
		sleep(1);

		res = getPressureChamber(c_ws, chamber->name, &p_chamber);
		if (res < 0) return;

		i++;
	}

	// close primary pumping valve
	primValveChangeState(c_ws, chamber->name, true, NULL);
	// TODO: set config parameter for timeout
	if (check_valve_state(&chamber->closed_to_prim_v, state_off, 20) < 0) return;
	sleep(3);

	res = getPressureChamber(c_ws, chamber->name, &p_chamber);
	if (res < 0) return;
	res = getPressureCryo(c_ws, chamber->name, &p_cryo);
	if (res < 0) return;

	// just in case
	if (p_cryo > p_chamber) return;

	// open cryo pumping valve
	cryoValveChangeState(c_ws, chamber->name, false, NULL);
	// TODO: set config parameter for timeout
	if (check_valve_state(&chamber->closed_to_cryo_v, state_on, 20) < 0) return;
}

void cryoCoolDown(struct client_workspace * c_ws, const char * chamber_name) {
	float p_cryo, p_ror;
	const int t_ror = 300;
	const int prim_timeout = get_float_value_config(c_ws->ws->config, "t_cryo_cool_down_prim_timeout");
	const float p_cryo_prim_th = get_float_value_config(c_ws->ws->config, "p_cryo_cool_down_prim");
	const float p_ror_th = get_float_value_config(c_ws->ws->config, "p_cryo_cool_down_ror") * t_ror/60;
	struct chamber * chamber;
	struct pump * prim_pump;
	int res;
	int i, j;

	res = getChamber(c_ws, chamber_name, &chamber);
	if (res < 0) return;

	res = getPump(c_ws, "prim", &prim_pump);
	if (res < 0) return;

	if (chamber->running_cryo != 0) return;
	if (chamber->cryo_temp < 280) return;

	stopVenting(c_ws, "ll", chamber_target);
	stopVenting(c_ws, "robot", chamber_target);
	stopVenting(c_ws, "sputt", chamber_target);
	stopVenting(c_ws, "ll", cryo_target);
	stopVenting(c_ws, "robot", cryo_target);
	stopVenting(c_ws, "sputt", cryo_target);

	sleep(1);

	res = getPressureCryo(c_ws, chamber->name, &p_cryo);
	if (res < 0) return;

	i = 0;
	p_ror = p_ror_th + 1; // so it always does at least one ROR
	while (true) {
		res = getPressureCryo(c_ws, chamber->name, &p_cryo);
		if (res < 0) return;

		j = 0;
		while (p_cryo > p_cryo_prim_th) {
			// pump until threshold, with timeout
			if (j == 0) {
				res = preparePrimCircuit(c_ws, chamber->name, prim_pump, getPressureCryo);
				if (res < 0) return;

				// open primary pumping valve
				cryoPrimValveChangeState(c_ws, chamber->name, false, NULL);
				// TODO: set config parameter for timeout
				if (check_valve_state(&chamber->closed_cryo_to_prim_v, state_on, 20) < 0) return;
			}
			if (j > prim_timeout) {
				// if timeout close valve
				cryoPrimValveChangeState(c_ws, chamber->name, true, NULL);
				return;
			}

			res = getPressureCryo(c_ws, chamber->name, &p_cryo);
			if (res < 0) return;

			sleep(1);

			j++;
		}

		// stop pumping and observe ROR over 5 min
		cryoPrimValveChangeState(c_ws, chamber->name, true, NULL);
		// TODO: set config parameter for timeout
		if (check_valve_state(&chamber->closed_cryo_to_prim_v, state_off, 20) < 0) return;

		// end condition
		if (p_ror < p_ror_th) break;

		res = getPressureCryo(c_ws, chamber->name, &p_cryo);
		if (res < 0) return;
		p_ror = p_cryo;

		sleep(t_ror);

		res = getPressureCryo(c_ws, chamber->name, &p_cryo);
		if (res < 0) return;
		p_ror = p_cryo - p_ror;

		i++;
	}

	// start cryo pump
	cryoPumpChangeState(c_ws, chamber->name, false, NULL);
}

void cryoHeatUp(struct client_workspace * c_ws, const char * chamber_name) {
	struct chamber * chamber;
	int res;

	res = getChamber(c_ws, chamber_name, &chamber);
	if (res < 0) return;

	if (chamber->running_cryo == 0 && chamber->cryo_temp > 280) return;

	// close cryo pumping valve
	cryoValveChangeState(c_ws, chamber->name, true, NULL);
	// TODO: set config parameter for timeout
	if (check_valve_state(&chamber->closed_to_cryo_v, state_off, 20) < 0) return;

	// stop cryo pump
	cryoPumpChangeState(c_ws, chamber->name, true, NULL);

	vent(c_ws, chamber_name, cryo_target);
}

void llPumpDown(struct client_workspace * c_ws) {
	pumpDown(c_ws, "ll");
}

void robotPumpDown(struct client_workspace * c_ws) {
	pumpDown(c_ws, "robot");
}

void sputtPumpDown(struct client_workspace * c_ws) {
	pumpDown(c_ws, "sputt");
}

void llCryoCoolDown(struct client_workspace * c_ws) {
	cryoCoolDown(c_ws, "ll");
}

void robotCryoCoolDown(struct client_workspace * c_ws) {
	cryoCoolDown(c_ws, "robot");
}

void sputtCryoCoolDown(struct client_workspace * c_ws) {
	cryoCoolDown(c_ws, "sputt");
}

void llCryoHeatUp(struct client_workspace * c_ws) {
	cryoHeatUp(c_ws, "ll");
}

void robotCryoHeatUp(struct client_workspace * c_ws) {
	cryoHeatUp(c_ws, "robot");
}

void sputtCryoHeatUp(struct client_workspace * c_ws) {
	cryoHeatUp(c_ws, "sputt");
}

bool robotGaugeChangeState(struct client_workspace * c_ws, char state, void * param __attribute__((unused))) {
	pdebug("client: robotGaugeChangeState %d\n", state);
	return true;
}

bool robotToCryoValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoValveChangeState(c_ws, "robot", close, param);
}

bool robotCryoPumpChangeState(struct client_workspace * c_ws, char stop, void * param) {
	return cryoPumpChangeState(c_ws, "robot", stop, param);
}

bool robotCryoToPrimValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoPrimValveChangeState(c_ws, "robot", close, param);
}

bool robotToPrimValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return primValveChangeState(c_ws, "robot", close, param);
}

bool robotVentValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "robotVentValveChangeState", close, "req_open_vent_v_robot", "req_close_vent_v_robot");
}

bool robotCryoGaugeChangeState(struct client_workspace * c_ws, char state, void * param __attribute__((unused))) {
	pdebug("client: robotCryoGaugeChangeState %d\n", state);
	return true;
}

bool robotCryoVentValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoVentValveChangeState(c_ws, "robot", close, param);
}

bool robotToSputtValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "robotToSputtValveChangeState", close, "req_open_trans_valve_sputt_robot", "req_close_trans_valve_sputt_robot");
}

bool sputtCapGaugeZero(struct client_workspace * c_ws, char close __attribute__((unused)), void * param __attribute__((unused))) {
	pdebug("client: sputtCapGaugeZero\n");
	return send_command_controllerclient(c_ws->controller_ws, "req_zero_vat_p_sputt", NULL)>=0;
}

int sputtCapGaugePressure(struct client_workspace * c_ws, float * pressure) {
	//TODO check _on variable to see if error bit is set
	*pressure = c_ws->sputt_spec_ws->vat_p;
	return 0;
}

bool sputtVATTargetPChange(struct client_workspace * c_ws, float p) {
	pdebug("client: sputtVATTargetPChange p=%.2e hPa\n", p);
	char p_s[10];
	sprintf(p_s, "%.2e", p);
	return send_command_controllerclient(c_ws->controller_ws, "req_set_vat_target_p_sputt", p_s)>=0;
}

bool sputtVATTargetApertureChange(struct client_workspace * c_ws, float aperture) {
	pdebug("client: sputtVATTargetApertureChange p=%.1f %\n", aperture);
	char aperture_s[10];
	sprintf(aperture_s, "%.1f", aperture);
	return send_command_controllerclient(c_ws->controller_ws, "req_set_vat_target_aperture_sputt", aperture_s)>=0;
} __attribute__((unused))

bool sputtGaugeChangeState(struct client_workspace * c_ws, char state, void * param __attribute__((unused))) {
	pdebug("client: sputtGaugeChangeState %d\n", state);
	return true;
}

bool sputtToCryoValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoValveChangeState(c_ws, "sputt", close, param);
}

bool sputtCryoPumpChangeState(struct client_workspace * c_ws, char stop, void * param) {
	return cryoPumpChangeState(c_ws, "sputt", stop, param);
}

bool sputtCryoToPrimValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoPrimValveChangeState(c_ws, "sputt", close, param);
}

bool sputtToPrimValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return primValveChangeState(c_ws, "sputt", close, param);
}

bool sputtVentValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "sputtVentValveChangeState", close, "req_open_vent_v_sputt", "req_close_vent_v_sputt");
}

bool sputtCryoGaugeChangeState(struct client_workspace * c_ws, char state, void * param __attribute__((unused))) {
	pdebug("client: sputtCryoGaugeChangeState %d\n", state);
	return true;
}

bool sputtCryoVentValveChangeState(struct client_workspace * c_ws, char close, void * param) {
	return cryoVentValveChangeState(c_ws, "sputt", close, param);
}

bool gasChangeFlow(struct modbus_workspace * mfc_ws, const char * gas, float flow) {
	pdebug("client: %sMFCChangeState %f\n", gas, flow);
	if (mfc_ws == NULL) {
		pdebug("client: %s MFC not connected\n", gas);
		return false;
	}
	return set_flow_sp_mfc(mfc_ws, flow) == 0;
}

bool gasZeroFlow(struct modbus_workspace * mfc_ws, const char * gas) {
	pdebug("client: %sMFCZeroFlow %f\n", gas);
	if (mfc_ws == NULL) {
		pdebug("client: %s MFC not connected\n", gas);
		return false;
	}
	return zero_flow_mfc(mfc_ws) == 0;
}

bool sputtN2MFCChangeFlow(struct client_workspace * c_ws, float flow) {
	return gasChangeFlow(c_ws->N2_mfc_ws, "N2", flow);
}

bool sputtArMFCChangeFlow(struct client_workspace * c_ws, float flow) {
	return gasChangeFlow(c_ws->Ar_mfc_ws, "Ar", flow);
}

bool sputtO2MFCChangeFlow(struct client_workspace * c_ws, float flow) {
	return gasChangeFlow(c_ws->O2_mfc_ws, "O2", flow);
}

bool sputtN2MFCZeroFlow(struct client_workspace * c_ws) {
	return gasZeroFlow(c_ws->N2_mfc_ws, "N2") == 0;
}

bool sputtArMFCZeroFlow(struct client_workspace * c_ws) {
	return gasZeroFlow(c_ws->Ar_mfc_ws, "Ar") == 0;
}

bool sputtO2MFCZeroFlow(struct client_workspace * c_ws) {
	return gasZeroFlow(c_ws->O2_mfc_ws, "O2") == 0;
}

bool sputtToN2ValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "sputtToN2ValveChangeState", close, "req_open_N2_v_sputt", "req_close_N2_v_sputt");
}

bool sputtToArValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "sputtToArValveChangeState", close, "req_open_Ar_v_sputt", "req_close_Ar_v_sputt");
}

bool sputtToO2ValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "sputtToO2ValveChangeState", close, "req_open_O2_v_sputt", "req_close_O2_v_sputt");
}

bool sputtSourceChangeState(struct client_workspace * c_ws, char vc_state, void * data) {
	bool state = vc_state == state_on;
	uint8_t source = *(int*) data;
	pdebug("client: sputtSourceChangeState state %d source %d\n", state, source);
	return act_shutterclient(c_ws->shutterclient_ws, source, state) == 0;
}

bool sputtWaterValveChangeState(struct client_workspace * c_ws, char close, void * param __attribute__((unused))) {
	return boolRequest(c_ws, "sputtToN2ValveChangeState", close, "req_open_water_v_sputt", "req_close_water_v_sputt");
}
