/*
 * Copyright (c) 2019-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef SYSTEMVIEWTAB_H
#define SYSTEMVIEWTAB_H

#include <QtWidgets>
#include <QPushButton>
#include <QtSvg>

#include "client/vacuumcomponent.h"

extern "C" {
#include "common/convergence.h"
#include "common/config_parser.h"
#include "specific/specific_chambers.h"
#include "client/client.h"
}

class SystemViewTab: public QWidget {
public:
	SystemViewTab(struct client_workspace *, QWidget * = nullptr);
	~SystemViewTab();
	void updateUIController();
	void updateUIPlasmaPower();
	void updateUIMFC();
	void updateWaferHandling();
	void updateUIShutters();

private:
	struct client_workspace * c_ws;
	void paintEvent(QPaintEvent *);
	void createVC();
	void connectVC(VacuumComponent *, VacuumComponent *, bool = true, QPoint = QPoint(0, 0), QPoint = QPoint(0, 0));
	void line(QPoint, QPoint);

	QPainter * painter;

	QWidget * actionsBox;
	void action(QWidget *, void (*)(struct client_workspace *));
	void actionInThread(QWidget *, void (*)(struct client_workspace *));

	VacuumComponent * systemToPrimPumpValve;
	VacuumComponent * primPump;
	VacuumComponent * cryoCompressor;
	VacuumComponent * primGauge;

	VacuumComponent * llGauge;
	VacuumComponent * llToCryoValve;
	VacuumComponent * llToPrimValve;
	VacuumComponent * llCryoPump;
	VacuumComponent * llCryoToPrimValve;
	VacuumComponent * llVentValve;
	VacuumComponent * llCryoGauge;
	VacuumComponent * llCryoVentValve;
	QPushButton * llVentButton;
	QPushButton * llPumpDownButton;
	QPushButton * llCryoCoolDownButton;
	QPushButton * llCryoHeatUpButton;

	VacuumComponent * llToRobotValve;

	VacuumComponent * robotGauge;
	VacuumComponent * robotToCryoValve;
	VacuumComponent * robotToPrimValve;
	VacuumComponent * robotCryoPump;
	VacuumComponent * robotCryoToPrimValve;
	VacuumComponent * robotVentValve;
	VacuumComponent * robotCryoGauge;
	VacuumComponent * robotCryoVentValve;
	QPushButton * robotVentButton;
	QPushButton * robotPumpDownButton;
	QPushButton * robotCryoCoolDownButton;
	QPushButton * robotCryoHeatUpButton;

	VacuumComponent * robotToSputtValve;

	VacuumComponent * sputtGauge;
	VacuumComponent * sputtCapGauge;
	VacuumComponent * sputtToCryoValve;
	VacuumComponent * sputtCryoPump;
	VacuumComponent * sputtCryoToPrimValve;
	VacuumComponent * sputtToPrimValve;
	VacuumComponent * sputtVentValve;
	VacuumComponent * sputtCryoGauge;
	VacuumComponent * sputtCryoVentValve;
	QPushButton * sputtVentButton;
	QPushButton * sputtPumpDownButton;
	QPushButton * sputtCryoCoolDownButton;
	QPushButton * sputtCryoHeatUpButton;

	VacuumComponent * sputtToArValve;
	VacuumComponent * ArMFC;
	VacuumComponent * sputtToO2Valve;
	VacuumComponent * O2MFC;
	VacuumComponent * sputtToN2Valve;
	VacuumComponent * N2MFC;

	QVector<VacuumComponent *> sputtSources;

	VacuumComponent * lift;
	VacuumComponent * robot;
	VacuumComponent * substrateHolder;

	QLabel * plasmaSourcesWaterFlowLabel;
	float ps_water_flow_max, ps_water_flow_min;
};

#endif // SYSTEMVIEWTAB_H
