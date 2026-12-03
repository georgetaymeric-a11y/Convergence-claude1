/*
 * Copyright (c) 2022-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef WAFERHANDLINGTAB_H
#define WAFERHANDLINGTAB_H

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QIntValidator>
#include <QDoubleValidator>

extern "C" {
#include "common/config_parser.h"
#include "client/client.h"
}

class WaferHandlingTab : public QWidget {
public:
	WaferHandlingTab(struct client_workspace *, QWidget * = nullptr);
private:
	struct whclient_workspace * whclient_ws;

	QLabel liftLabel;
	QPushButton initLiftButton;
	QPushButton homeLiftButton; QPushButton rebootLiftButton; QPushButton resetLiftButton;
	QLabel zLiftLabel; QLineEdit zActualLiftEdit;
	QLabel z0LiftLabel; QLineEdit z0LiftEdit;
	QLabel dzLiftLabel; QLineEdit dzLiftEdit;
	QLabel slotLiftLabel; QLineEdit slotLiftEdit; QPushButton slotMoveLiftButton;
	QLabel relzLiftLabel; QLineEdit relzLiftEdit; QPushButton relMoveLiftButton;
	int slotMoveLift();
	int relMoveLift();

	QLabel robotLabel;
	QPushButton initRobotButton; QPushButton resetRobotButton;
	QLabel rRobotLabel; QLineEdit rRobotEdit; QLineEdit rActualRobotEdit; QPushButton rMoveRobotButton;
	QLabel thetaRobotLabel; QLineEdit thetaRobotEdit; QLineEdit thetaActualRobotEdit; QPushButton thetaMoveRobotButton;
	QLabel zRobotLabel; QLineEdit zRobotEdit; QLineEdit zActualRobotEdit; QPushButton zMoveRobotButton;
	QLabel stationDropRobotLabel; QLineEdit stationDropRobotEdit;
	QLabel stationRobotLabel; QLineEdit stationRobotEdit;
	QPushButton loadStationRobotButton, defineStationRobotButton, getStationRobotButton, putStationRobotButton;
	int rMoveRobot();
	int thetaMoveRobot();
	int zMoveRobot();
	int loadStationRobot();
	int defineStationRobot();
	int getStationRobot();
	int putStationRobot();
	void updateReadings();

	QLabel holderLabel;
	QPushButton initHolderButton; QPushButton homeHolderButton; QPushButton rebootHolderButton; QPushButton resetHolderButton; QPushButton loadingPosHolderButton;
	QLabel thetaHolderLabel; QLineEdit thetaHolderEdit; QLineEdit thetaActualHolderEdit; QPushButton thetaMoveHolderButton;
	QLabel omegaHolderLabel; QLineEdit omegaHolderEdit; QLineEdit omegaActualHolderEdit; QPushButton omegaMoveHolderButton; QPushButton omegaStopHolderButton;
	int thetaMoveHolder();
	int omegaMoveHolder();

};

#endif // WAFERHANDLINGTAB_H
