/*
 * Copyright (c) 2019-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef CLIENT_H
#define CLIENT_H

#include <stdio.h>
#include <stdbool.h>
#include <pthread.h>

#include "common/convergence.h"
#include "common/config_parser.h"
#include "specific/specific_chambers.h"
#include "client/mfc.h"
#include "client/waferhandlingclient.h"
#include "client/plasmapowerclient.h"
#include "client/powerrouterclient.h"
#include "client/controllerclient.h"
#include "client/shutterclient.h"
#include "common/optris.h"
#include "common/heat_ps.h"
#include "common/pid.h"

struct client_workspace {
	struct workspace * ws;
	struct modbus_workspace * motor_ws;
	struct controllerclient_workspace * controller_ws;
	struct shutterclient_workspace * shutterclient_ws;
	struct rio_workspace * rio_ws;
	struct ppclient_workspace * ppclient_ws;
	struct prclient_workspace * prclient_ws;
	struct whclient_workspace * whclient_ws;
	struct optris_workspace * optris_ws;
	struct heat_ps_workspace * heat_ps_ws;
	struct pid_workspace * pid_ws;
	struct modbus_workspace * N2_mfc_ws;
	float N2_mfc_flow, N2_mfc_flow_sp, N2_mfc_temp;
	struct modbus_workspace * Ar_mfc_ws;
	float Ar_mfc_flow, Ar_mfc_flow_sp, Ar_mfc_temp;
	struct modbus_workspace * O2_mfc_ws;
	float O2_mfc_flow, O2_mfc_flow_sp, O2_mfc_temp;
	int new_rio_data, new_controller_data, new_mfc_data;
	struct sputt_workspace * sputt_spec_ws;
	int nb_sputt_sources;
	const char ** sputt_sources;
};

void launch_status_threads(struct workspace *);

struct client_workspace * init_client();

int getPressureChamber(struct client_workspace *, const char *, float *);
bool systemToPrimPumpValveChangeState(struct client_workspace *, char, void *);
bool primPumpChangeState(struct client_workspace *, char, void *);
bool cryoCompressorChangeState(struct client_workspace *, char, void *);
bool primGaugeChangeState(struct client_workspace *, char, void *);
bool llGaugeChangeState(struct client_workspace *, char, void *);
bool llToCryoValveChangeState(struct client_workspace *, char, void *);
bool llCryoPumpChangeState(struct client_workspace *, char, void *);
bool llCryoToPrimValveChangeState(struct client_workspace *, char, void *);
bool llToPrimValveChangeState(struct client_workspace *, char, void *);
bool llVentValveChangeState(struct client_workspace *, char, void *);
bool llCryoGaugeChangeState(struct client_workspace *, char, void *);
bool llCryoVentValveChangeState(struct client_workspace *, char, void *);
bool llToRobotValveChangeState(struct client_workspace *, char, void *);
void llVent(struct client_workspace *);
void llPumpDown(struct client_workspace *);
void llCryoCoolDown(struct client_workspace *);
void llCryoHeatUp(struct client_workspace *);

bool robotGaugeChangeState(struct client_workspace *, char, void *);
bool robotToCryoValveChangeState(struct client_workspace *, char, void *);
bool robotCryoPumpChangeState(struct client_workspace *, char, void *);
bool robotCryoToPrimValveChangeState(struct client_workspace *, char, void *);
bool robotToPrimValveChangeState(struct client_workspace *, char, void *);
bool robotVentValveChangeState(struct client_workspace *, char, void *);
bool robotCryoGaugeChangeState(struct client_workspace *, char, void *);
bool robotCryoVentValveChangeState(struct client_workspace *, char, void *);
bool robotToSputtValveChangeState(struct client_workspace *, char, void *);
void robotVent(struct client_workspace *);
void robotPumpDown(struct client_workspace *);
void robotCryoCoolDown(struct client_workspace *);
void robotCryoHeatUp(struct client_workspace *);

int sputtPressure(struct client_workspace *, float *);
bool sputtGaugeChangeState(struct client_workspace *, char, void *);
bool sputtCapGaugeZero(struct client_workspace *, char, void *);
int sputtCapGaugePressure(struct client_workspace *, float *);
bool sputtVATTargetPChange(struct client_workspace *, float);
bool sputtVATTargetApertureChange(struct client_workspace *, float);
bool sputtToCryoValveChangeState(struct client_workspace *, char, void *);
bool sputtCryoPumpChangeState(struct client_workspace *, char, void *);
bool sputtCryoToPrimValveChangeState(struct client_workspace *, char, void *);
bool sputtToPrimValveChangeState(struct client_workspace *, char, void *);
bool sputtVentValveChangeState(struct client_workspace *, char, void *);
bool sputtCryoGaugeChangeState(struct client_workspace *, char, void *);
bool sputtCryoVentValveChangeState(struct client_workspace *, char, void *);
bool sputtArMFCChangeFlow(struct client_workspace *, float);
bool sputtO2MFCChangeFlow(struct client_workspace *, float);
bool sputtN2MFCChangeFlow(struct client_workspace *, float);
bool sputtN2MFCZeroFlow(struct client_workspace *);
bool sputtArMFCZeroFlow(struct client_workspace *);
bool sputtO2MFCZeroFlow(struct client_workspace *);
bool sputtToN2ValveChangeState(struct client_workspace *, char, void *);
bool sputtToArValveChangeState(struct client_workspace *, char, void *);
bool sputtToO2ValveChangeState(struct client_workspace *, char, void *);
bool sputtSourceChangeState(struct client_workspace *, char, void *);
bool sputtWaterValveChangeState(struct client_workspace *, char, void *);
void sputtVent(struct client_workspace *);
void sputtPumpDown(struct client_workspace *);
void sputtCryoCoolDown(struct client_workspace *);
void sputtCryoHeatUp(struct client_workspace *);

#endif // CLIENT_H
