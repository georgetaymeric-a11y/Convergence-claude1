/*
 * Copyright (c) 2020-2026 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PROCESSITEM_H
#define PROCESSITEM_H

#include <QString>
#include <QDomDocument>
#include <vector>
#include <iterator>
#include <tuple>

extern "C" {
#include "config_parser.h"
}

static std::vector<QString> names = {"move", "layer", "go", "temp"};//, "gas_open", "gas_close", "power_on", "power_off", "shutter_open", "shutter_close"};
static QString move_attribs[] = {"from", "to", "pressure", "temp"};
static QString layer_attribs[] = {"pressure", "pressure_ignition", "flow_Ar", "flow_O2", "flow_N2", "time_pre", "time_freq", "freq_sh", "time_angle", "angle_sh", "temp", "pressure_residual", "ps1_material", "ps1_regvalue", "ps2_material", "ps2_regvalue", "ps3_material", "ps3_regvalue", "ps4_material", "ps4_regvalue", "ps5_material", "ps5_regvalue", "ps6_material", "ps6_regvalue"};
static QString go_attribs[] = {"times", "to"};
static QString gas_open_attribs[] = {"gas", "flow"};
static QString gas_close_attribs[] = {"gas"};
static QString power_on_attribs[] = {"material", "power", "current"};
static QString material_attribs[] = {"material"};
static QString temp_attribs[] = {"temp_target", "temp_ramp", "time_freq", "freq_sh"};

static std::pair<const QString, const QString> attr_not_found = {"none", "none"};

class ProcessItem {
private:
	void checkMove(struct config_workspace *);
	void checkLayer();
	void checkGo();
	void checkTemp();
public:
	const QString name;
	QString value;
	QString valueUnits;
	std::vector<std::tuple<QString, QString, QString>> attribs;
	ProcessItem(QString);
	ProcessItem(QDomElement &);
	static const std::vector<QString> & getNames();
	std::pair<const QString, const QString> getAttr(const QString &);
	void check(struct config_workspace *);
};

#endif // PROCESSITEM_H
