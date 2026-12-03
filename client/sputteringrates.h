/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef SPUTTERINGRATES_H
#define SPUTTERINGRATES_H

#include <cstdint>
#include <vector>
#include <QString>

class SputteringRates {
	class SputteringRate {
	public:
		enum plasmaPowerType {DC, RF};
		enum gas {Ar, N2, O2};
	private:
		QString material;
		uint8_t source;
		enum plasmaPowerType power;
		float pressure;
		float current;
		enum gas gas;
		float flow;
		float rate;
	public:
		SputteringRate(const QString &);
		static enum plasmaPowerType StringToPlasmaPowerType(const QString &);
		static enum gas StringToGas(const QString &);
		bool matches(const QString &, uint8_t, enum plasmaPowerType, float, float, enum gas, float);
		float getRate();
	};
	std::vector<SputteringRate> rates;
public:
	SputteringRates(const QString &);
	float getRate(const QString &, uint8_t, const QString &, float, float, const QString &, float);
};

#endif // SPUTTERINGRATES_H
