#include "processitem.h"

extern "C" {
#include "waferhandling.h"
}

QString getUnits(const QString & mag) {
	if (!mag.compare("thickness"))					return "nm";
	else if (mag.startsWith("pressure", Qt::CaseInsensitive))	return "hPa";
	else if (mag.startsWith("flow", Qt::CaseInsensitive))		return "sccm";
	else if (!mag.compare("current"))				return "mA";
	else if (mag.startsWith("time", Qt::CaseInsensitive)
	         && mag.compare("times", Qt::CaseInsensitive))		return "s";
	else if (!mag.compare("wait"))					return "s";
	else if (mag.startsWith("freq", Qt::CaseInsensitive))		return "Hz";
	else if (mag.startsWith("angle", Qt::CaseInsensitive))		return "deg";
	else if (mag.startsWith("temp", Qt::CaseInsensitive))		return "K";
	return "";
}

ProcessItem::ProcessItem(QString name): name(name) {
	QString * attrList = nullptr;
	QString attrValue;
	QString attrUnits;
	int nb_attribs = 0;

	if (!name.compare("move")) {
		nb_attribs = sizeof(move_attribs)/sizeof(move_attribs[0]);
		attrList = move_attribs;
	} else if (!name.compare("layer")) {
		nb_attribs = sizeof(layer_attribs)/sizeof(layer_attribs[0]);
		attrList = layer_attribs;
	} else if (!name.compare("go")) {
		nb_attribs = sizeof(go_attribs)/sizeof(go_attribs[0]);
		attrList =go_attribs;
	} else if (!name.compare("gas_open")) {
		nb_attribs = sizeof(gas_open_attribs)/sizeof(gas_open_attribs[0]);
		attrList = gas_open_attribs;
	} else if (!name.compare("gas_close")) {
		nb_attribs = sizeof(gas_close_attribs)/sizeof(gas_close_attribs[0]);
		attrList = gas_close_attribs;
	} else if (!name.compare("power_on")) {
		nb_attribs = sizeof(power_on_attribs)/sizeof(power_on_attribs[0]);
		attrList = power_on_attribs;
	} else if (!name.compare("power_off") || !name.compare("shutter_open") || !name.compare("shutter_close")) {
		nb_attribs = sizeof(material_attribs)/sizeof(material_attribs[0]);
		attrList = material_attribs;
	} else if (!name.compare("temp")) {
		nb_attribs = sizeof(temp_attribs)/sizeof(temp_attribs[0]);
		attrList = temp_attribs;
	}

	for (int i = 0; i<nb_attribs; i++) {
		attrValue = "undef";
		attrUnits = getUnits(attrList[i]);
		attribs.push_back({attrList[i], attrValue, attrUnits});
	}
}

ProcessItem::ProcessItem(QDomElement & e): ProcessItem(e.tagName()) {
	QDomNodeList attr_e_list;
	QDomNode attr_n;
	QDomElement attr_e;

	if (attribs.size() == 0) {
		value = e.text();
		valueUnits = getUnits(name);
	}

	for (size_t i = 0; i<attribs.size(); i++) {
		QString & attrName = std::get<0>(attribs[i]);
		QString & attrValue = std::get<1>(attribs[i]);
		attr_e_list = e.elementsByTagName(attrName);
		attr_n = attr_e_list.at(0);
		if (!attr_n.isNull()) {
			attr_e = attr_n.toElement();
			if (!attr_e.isNull()) attrValue = attr_e.text();
		}
	}
}

const std::vector<QString> & ProcessItem::getNames() {
	return names;
}

std::pair<const QString, const QString> ProcessItem::getAttr(const QString & key) {
	for (auto attr : attribs) if (std::get<0>(attr).compare(key) == 0) return std::make_pair(std::get<1>(attr), std::get<2>(attr));
	return attr_not_found;
}

static void enforceNotUndef(const QString & name, const QString & string) {
	if (!string.compare("undef")) throw QString("invalid undef value for %1").arg(name);
}

static void enforceOneDef(const QString & name1, const QString & string1, const QString & name2, const QString & string2) {
	if (!string1.compare("undef") && !string2.compare("undef")) throw QString("invalid undef value for %1 and %2 simultaneously").arg(name1).arg(name2);
}

static void enforceOneUndef(const QString & name1, const QString & string1, const QString & name2, const QString & string2) {
	enforceOneDef(name1, string1, name2, string2);
	if (string1.compare("undef") && string2.compare("undef")) throw QString("invalid defined values for %1 and %2 simultaneously").arg(name1).arg(name2);
}

static bool checkFloat(QString name, QString string, QString exception = nullptr) {
	if (!exception.isEmpty() && !string.compare(exception)) return 0;
	bool ok;
	string.toFloat(&ok);
	if (!ok && name!=nullptr) throw QString("%1 must be a number (floating point or integer)").arg(name);
	return ok;
}

static bool checkInt(QString name, QString string, QString exception = nullptr) {
	if (!exception.isEmpty() && !string.compare(exception)) return 0;
	bool ok;
	string.toInt(&ok);
	if (!ok && name!=nullptr) throw QString("%1 must be a number (integer)").arg(name);
	return ok;
}

void ProcessItem::check(struct config_workspace * config) {
	if (!this->name.compare("layer")) this->checkLayer();
	else if (!this->name.compare("move")) this->checkMove(config);
	else if (!this->name.compare("go")) this->checkGo();
	else if (!this->name.compare("temp")) this->checkTemp();
}

void ProcessItem::checkLayer() {
	std::vector<QString> layer_materials;
	layer_materials.push_back(std::get<0>(this->getAttr("ps1_material")));
	layer_materials.push_back(std::get<0>(this->getAttr("ps2_material")));
	layer_materials.push_back(std::get<0>(this->getAttr("ps3_material")));
	layer_materials.push_back(std::get<0>(this->getAttr("ps4_material")));
	layer_materials.push_back(std::get<0>(this->getAttr("ps5_material")));
	layer_materials.push_back(std::get<0>(this->getAttr("ps6_material")));
	std::vector<QString> layer_regvalues;
	layer_regvalues.push_back(std::get<0>(this->getAttr("ps1_regvalue")));
	layer_regvalues.push_back(std::get<0>(this->getAttr("ps2_regvalue")));
	layer_regvalues.push_back(std::get<0>(this->getAttr("ps3_regvalue")));
	layer_regvalues.push_back(std::get<0>(this->getAttr("ps4_regvalue")));
	layer_regvalues.push_back(std::get<0>(this->getAttr("ps5_regvalue")));
	layer_regvalues.push_back(std::get<0>(this->getAttr("ps6_regvalue")));
	if (layer_materials.size() != layer_regvalues.size()) throw QString("bug at ProcessItem::checkLayer");
	const QString & layer_pre_sputtering = std::get<0>(this->getAttr("time_pre"));
	const QString & layer_time_freq = std::get<0>(this->getAttr("time_freq"));
	const QString & layer_time_angle = std::get<0>(this->getAttr("time_angle"));
	const QString & layer_pressure = std::get<0>(this->getAttr("pressure"));
	const QString & layer_pressure_ignition = std::get<0>(this->getAttr("pressure_ignition"));
	const QString & layer_flow_Ar = std::get<0>(this->getAttr("flow_Ar"));
	const QString & layer_flow_O2 = std::get<0>(this->getAttr("flow_O2"));
	const QString & layer_flow_N2 = std::get<0>(this->getAttr("flow_N2"));
	const QString & layer_freq_sh = std::get<0>(this->getAttr("freq_sh"));
	const QString & layer_angle_sh = std::get<0>(this->getAttr("angle_sh"));
	const QString & layer_pressure_residual = std::get<0>(this->getAttr("pressure_residual"));
	const QString & layer_temp = std::get<0>(this->getAttr("temp"));

	int nb_materials = 0;
	for (size_t i=0; i<layer_materials.size(); i++) {
		if ((layer_materials[i].compare("undef")==0) != (layer_regvalues[i].compare("undef")==0)) throw QString("for power supply %1, either all or no parameters can be undef").arg(i);
		if (!layer_materials[i].compare("undef")) continue;
		checkFloat(QString("ps%1_regvalue").arg(i), layer_regvalues[i]);
		nb_materials++;
	}
	if (nb_materials == 0) throw QString("at least one material must be used");

	enforceNotUndef("pressure", layer_pressure);
	checkFloat("pressure", layer_pressure);

	if (	!checkFloat(nullptr, layer_flow_Ar, "undef") &&
		!checkFloat(nullptr, layer_flow_O2, "undef") &&
		!checkFloat(nullptr, layer_flow_N2, "undef")) throw QString("at least one gas must be used");

	// allow none value
	checkFloat("pressure_residual", layer_pressure_residual, "none");

	// allow undef value
	checkFloat("time_pre", layer_pre_sputtering, "undef");
	checkFloat("pressure_ignition", layer_pressure_ignition, "undef");
	checkFloat("temp", layer_temp, "undef");

	enforceOneDef("freq_sh", layer_freq_sh, "angle_sh", layer_angle_sh);
	enforceOneDef("time_freq", layer_time_freq, "time_angle", layer_time_angle);
	if (layer_time_freq.compare("undef")) {
		enforceNotUndef("freq_sh", layer_freq_sh);
		checkFloat("time_freq", layer_time_freq);
		checkFloat("freq_sh", layer_freq_sh);
		//TODO: remove once proper homing is done at sample holder. currently done at gear; int32_t mdeg limit: (2**31 - 1)/360/1000
		if (layer_time_freq.toFloat() > 5900) throw QString("keep time under 5900s");
	}
	if (layer_time_angle.compare("undef"))	{
		enforceNotUndef("angle_sh", layer_angle_sh);
		checkFloat("time_angle", layer_time_angle);
		checkFloat("angle_sh", layer_angle_sh);
	}
}

void ProcessItem::checkMove(struct config_workspace * config) {
	const QString & from = std::get<0>(this->getAttr("from"));
	const QString & to = std::get<0>(this->getAttr("to"));
	const QString & pressure = std::get<0>(this->getAttr("pressure"));
	const QString & temp = std::get<0>(this->getAttr("temp"));
	enforceNotUndef("from", from);
	enforceNotUndef("to", to);
	enforceNotUndef("pressure", pressure);
	struct robot_stations_workspace * rs = read_stations_wh(config);
	if (!valid_location_wh(rs, from.toStdString().c_str())) throw QString("invalid move from location ")+from;
	if (!valid_location_wh(rs, to.toStdString().c_str())) throw QString("invalid move to location ")+to;
	free_robot_stations_workspace(rs);
	checkFloat("pressure", pressure);
	checkFloat("temp", temp, "undef");
}

void ProcessItem::checkGo() {
	const QString & to = std::get<0>(this->getAttr("to"));
	const QString & times = std::get<0>(this->getAttr("times"));
	enforceNotUndef("to", to);
	enforceNotUndef("times", times);
	checkInt("to", to);
	checkInt("time", times);
}

void ProcessItem::checkTemp() {
	const QString & temp_ramp = std::get<0>(this->getAttr("temp_ramp"));
	const QString & temp_target = std::get<0>(this->getAttr("temp_target"));
	const QString & time_freq = std::get<0>(this->getAttr("time_freq"));
	const QString & freq_sh = std::get<0>(this->getAttr("freq_sh"));
	checkFloat("temp_ramp", temp_ramp, "undef");
	checkFloat("temp_target", temp_target);
	checkFloat("time_freq", time_freq);
	checkFloat("freq_sh", freq_sh, "undef");
}

