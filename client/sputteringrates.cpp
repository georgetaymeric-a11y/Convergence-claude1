#include "sputteringrates.h"

#include <QStringList>
#include <QFile>

class commentException: public std::exception {};

SputteringRates::SputteringRate::SputteringRate(const QString & string) {
	QString neat_string = string.trimmed();
	if (neat_string[0] == '#') throw commentException();
	auto tokens = neat_string.split('\t');
	int i = 0;
	for (auto token: tokens) {
		switch (i) {
			case 0:	material = token; break;
			case 1: source = token.toUInt(); break;
			case 2: power = StringToPlasmaPowerType(token); break;
			case 3: pressure = token.toFloat(); break;
			case 4: current = token.toFloat()/1000; break;
			case 5: gas = StringToGas(token); break;
			case 6: flow = token.toFloat(); break;
			case 7: rate = token.toFloat();
				if (rate < 0) throw QString("invalid negative rate on line: ") + neat_string;
				break;
			default: throw QString("invalid syntax of: ") + neat_string;
		}
		i++;
	}
}

float SputteringRates::SputteringRate::getRate() {
	return rate;
}

enum SputteringRates::SputteringRate::plasmaPowerType SputteringRates::SputteringRate::StringToPlasmaPowerType(const QString & stringPlasmaPowerType) {
	if (!stringPlasmaPowerType.compare("DC", Qt::CaseInsensitive)) return DC;
	if (!stringPlasmaPowerType.compare("RF", Qt::CaseInsensitive)) return RF;
	throw QString("invalid plasma power type: ") + stringPlasmaPowerType;
}

enum SputteringRates::SputteringRate::gas SputteringRates::SputteringRate::StringToGas(const QString & stringGas) {
	if (!stringGas.compare("Ar", Qt::CaseInsensitive)) return Ar;
	if (!stringGas.compare("N2", Qt::CaseInsensitive)) return N2;
	if (!stringGas.compare("O2", Qt::CaseInsensitive)) return O2;
	throw QString("invalid gas: ") + stringGas;
}

bool equalWithinTolerance(float value1, float value2, float tolerance) {
	return abs(value1-value2)/value1 <= tolerance;
}

bool SputteringRates::SputteringRate::matches(const QString & material, uint8_t source, enum plasmaPowerType power, float pressure, float current, enum gas gas, float flow) {
	if (this->material.compare(material)) return false;
	if (this->source != source) return false;
	if (this->power != power) return false;
	if (!equalWithinTolerance(this->pressure, pressure, 3e-2)) return false;
	if (!equalWithinTolerance(this->current, current, 5e-3)) return false;
	if (this->gas != gas) return false;
	if (!equalWithinTolerance(this->flow, flow, 1e-2)) return false;
	return true;
}

SputteringRates::SputteringRates(const QString & fileName) {
	QFile file(fileName);
	if (!file.open(QFile::ReadOnly | QFile::Text)) throw QString("error opening sputtering rates file");
	auto lines = QString(file.readAll()).split('\n');
	for (auto line: lines) {
		try {
			rates.push_back(SputteringRate(line));
		} catch (const commentException &) {}
	}
}

float SputteringRates::getRate(const QString & material, uint8_t source, const QString & power, float pressure, float current, const QString & gas, float flow) {
	for (auto rate: rates) if (rate.matches(material, source, SputteringRate::StringToPlasmaPowerType(power), pressure, current, SputteringRate::StringToGas(gas), flow)) return rate.getRate();
	throw QString("rate not found");
}
