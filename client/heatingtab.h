/*
 * Copyright (c) 2024-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef HEATINGTAB_H
#define HEATINGTAB_H

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

extern "C" {
#include "common/config_parser.h"
#include "client/client.h"
}

class HeatingTab : public QWidget {
public:
	HeatingTab(struct client_workspace *, QWidget * = nullptr);
private:
	struct optris_workspace * optris_ws;
	struct heat_ps_workspace * heat_ps_ws;
	struct pid_workspace * pid_ws;
	QLabel pyroLabel;
	QLabel tempLabel; QLineEdit tempActualEdit;
	QLabel heatPSLabel;
	QLabel voltageSPLabel; QLineEdit voltageSPEdit; QLineEdit voltageSPActualEdit; QLineEdit voltageActualEdit; QPushButton setVoltageSPButton;
	int setVoltage();
	QLabel currentSPLabel; QLineEdit currentSPEdit; QLineEdit currentSPActualEdit; QLineEdit currentActualEdit; QPushButton setCurrentSPButton;
	int setCurrent();
	QLabel powerLabel; QLineEdit powerActualEdit;
	QLabel voltagePLabel; QLineEdit voltagePEdit; QLineEdit voltagePActualEdit; QPushButton setVoltagePButton;
	int setVoltageP();
	QLabel stateLabel; QLineEdit stateActualEdit; QPushButton turnOnButton; QPushButton turnOffButton;
	int turnOn();
	int turnOff();

	QLabel PIDLabel;
	QLabel targetTempLabel; QLineEdit targetTempEdit; QLineEdit targetTempActualEdit; QPushButton setTargetTempButton;
	void setTargetTemp();
	QLabel rampLabel; QLineEdit rampEdit; QLineEdit rampActualEdit; QPushButton setRampButton;
	void setRamp();
	QLabel maxOutputRampLabel; QLineEdit maxOutputRampEdit; QLineEdit maxOutputRampActualEdit; QPushButton setMaxOutputRampButton;
	void setMaxOutputRamp();
	QLabel maxRampDeltaLabel; QLineEdit maxRampDeltaEdit; QLineEdit maxRampDeltaActualEdit; QPushButton setMaxRampDeltaButton;
	void setMaxRampDelta();
	QLabel pLabel; QLineEdit pEdit; QLineEdit pActualEdit; QPushButton setPButton;
	QLabel iLabel; QLineEdit iEdit; QLineEdit iActualEdit; QPushButton setIButton;
	QLabel dLabel; QLineEdit dEdit; QLineEdit dActualEdit; QPushButton setDButton;
	void setP();
	void setI();
	void setD();

	void updateReadings();

};

#endif // HEATINGTAB_H
