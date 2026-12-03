/*
 * Copyright (c) 2022-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PROCESSLOGGER_H
#define PROCESSLOGGER_H

#include <mutex>
#include <condition_variable>
#include <chrono>

#include <QFile>

extern "C" {
#include "client/client.h"
}

#include "common/process.h"

struct ProcessCondition {
	QString material;
	int source_nb;
	int plasma_power;
	float pressure;
	int reading_i;
	float reading;
	int readingMean_i;
	float mean;
	float M2;
	int count;
	ProcessCondition(QString, int, int, float, int, float, int);
	bool operator==(const ProcessCondition &);
};

class ProcessLogger {
	struct client_workspace * c_ws;
	int slot;
	QString logFileName;
	QFile * logFile;
	QString processFileName;
	Process * process;
	bool logging;
	std::mutex loggingMutex;
	std::condition_variable loggingCV;
	std::chrono::system_clock::time_point startTime;
	void thread();
	std::vector<ProcessCondition> processConditions;
public:
	ProcessLogger(struct client_workspace *);
	~ProcessLogger();
	void turn(bool);
	void start(int, QString, Process *, QString);
	void stop();
	void addProcessCondition(ProcessCondition);
};

#endif // PROCESSLOGGER_H
