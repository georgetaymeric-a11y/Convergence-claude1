/*
 * Copyright (c) 2020-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PROCESSTAB_H
#define PROCESSTAB_H

#include <QWidget>
#include <QPushButton>
#include <QLineEdit>

#include "grid.h"

extern "C" {
#include "client/client.h"
}

#include "client/vacuumcomponent.h"
#include "client/slotll.h"
#include "client/processrunner.h"

class ProcessTab: public QWidget {
public:
	explicit ProcessTab(struct client_workspace *, QWidget * = nullptr);
	void startProcess();
	void stopProcess();
private:
	struct client_workspace * c_ws;
	void runnerWatchdog();
	void validateCommand();
	void clearMessages();

	std::vector<SlotLL *> slotsCassette;
	QPushButton startButton, stopButton;
	QLineEdit nextCommandEdit;
	QPushButton validateButton;
	QLabel messagesLabel;
	QListWidget messages;
	QPushButton clearMessagesButton;
	ProcessRunner runner;
};

#endif // PROCESSTAB_H
