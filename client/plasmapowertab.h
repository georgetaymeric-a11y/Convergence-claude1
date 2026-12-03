/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PLASMAPOWERTAB_H
#define PLASMAPOWERTAB_H

#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QComboBox>
#include <QDoubleValidator>

extern "C" {
#include "client/client.h"
#include "client/plasmapowerclient.h"
}

class PlasmaPower : public QWidget {
	struct ppclient_workspace * ppclient_ws;
	int pp_i;
	QLabel name;
	QComboBox regComboBox;
	QLineEdit valueRegEdit;
	QPushButton valueRegButton;
	std::vector<std::tuple<QLabel *, QLineEdit *>> readingsValues;
	QPushButton powerOnButton;
	QPushButton powerOffButton;
	void changeReg();
	void changeValueReg();
	void power_on();
	void power_off();
public:
	PlasmaPower(QWidget *, struct ppclient_workspace *, int, int, int, QStringList &, QStringList &);
	void updateReadings();
};

class PlasmaPowerTab : public QWidget {
	struct ppclient_workspace * ppclient_ws;
	QPushButton openWaterValveButton, closeWaterValveButton;
public:
	PlasmaPowerTab(struct client_workspace *, QWidget * = nullptr);
	~PlasmaPowerTab();

	std::vector<PlasmaPower *> ppList;
	void updateReadings();

};

#endif // PLASMAPOWERTAB_H
