/*
 * Copyright (c) 2022-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PROCESSRUNNER_H
#define PROCESSRUNNER_H

#include <vector>
#include <mutex>
#include <condition_variable>

#include <QListWidget>

#include "common/process.h"
#include "client/sputteringrates.h"
#include "client/processlogger.h"

extern "C" {
#include "client/client.h"
}

class ProcessRunner {
	struct client_workspace * c_ws;
	std::vector<std::tuple<int, QString, QString, Process *>> * processes;
	void thread(QListWidget *);
	std::mutex runRequestMutex;
	std::condition_variable runRequestCV;
	bool runRequest;
	std::mutex processesMutex;
	std::mutex validateMutex;
	std::condition_variable validateCV;
	bool awaitValidation;
	QString validationCommand;
	bool running;
	ProcessLogger logger;
	QListWidget * output;
	std::list<std::tuple<int, int, int>> loops;
	void setProcessGas(QString, float, bool (*)(struct client_workspace *, char, void *), bool (*)(struct client_workspace *, float), int8_t *, float *);
	void stopProcessGas();
	void treatMoveProcessItem(int, ProcessItem *);
	void treatLayerProcessItem(ProcessItem *);
	void treatGoProcessItem(int, ProcessItem *, int &);
	void treatProcessItem(bool, int, int, ProcessItem *, int &);
	void treatTempProcessItem(ProcessItem *);
	void stopProcess(const std::vector<int> &s);
	void waitForTargetTemp(float, float, int, float);
	bool askValidation(const QString &);
	void turn(bool);
	void setProcessPressure(float, int);
	const QColor red = QColor("#c00000");
	const QColor green = QColor("#00c000");
public:
	ProcessRunner(struct client_workspace *, QListWidget *);
	void setProcesses(std::vector<std::tuple<int, QString, QString, Process *>> *);
	void start();
	void stop();
	bool isRunning();
	bool awaitingValidation(QString &);
	void validate();
};

#endif // PROCESSRUNNER_H
