#include "processtab.h"

#include <thread>

#include "grid.h"

ProcessTab::ProcessTab(struct client_workspace * c_ws, QWidget * parent):
        QWidget(parent), startButton(this), stopButton(this), nextCommandEdit(this), validateButton(this), messagesLabel(this), messages(this), clearMessagesButton(this), runner(c_ws, &messages)
{
	for (auto i=0; i<get_int_value_config(c_ws->ws->config, "number_of_slots"); i++) {
		SlotLL * slotLL = new SlotLL(i+1, grid.x(), (0.75*i + 1)*grid.y(), 8*grid.x(), this);
		slotsCassette.push_back(slotLL);
	}
	startButton.setText("Start batch");
	startButton.move(19*grid.x(), grid.y());
	startButton.setFixedWidth(3*grid.x());
	connect(&startButton, &QPushButton::clicked, this, &ProcessTab::startProcess);
	stopButton.setText("Stop batch");
	stopButton.move(startButton.x() + 4*grid.x(), grid.y());
	stopButton.setFixedWidth(3*grid.x());
	stopButton.setEnabled(false);
	connect(&stopButton, &QPushButton::clicked, this, &ProcessTab::stopProcess);
	nextCommandEdit.move(startButton.x(), 1.75*grid.y());
	nextCommandEdit.setFixedWidth(8*grid.x());
	nextCommandEdit.setEnabled(false);
	validateButton.setText("Validate command");
	validateButton.move(startButton.x() + 9*grid.x(), 1.75*grid.y());
	validateButton.setEnabled(false);
	connect(&validateButton, &QPushButton::clicked, this, &ProcessTab::validateCommand);

	messagesLabel.setText("Messages");
	messagesLabel.move(startButton.x(), 3*grid.y());
	messages.move(startButton.x(), messagesLabel.y() + 0.5*grid.y());
	messages.setFixedSize(15*grid.x(), 5*grid.y());
	messages.setSelectionMode(QAbstractItemView::NoSelection);
	clearMessagesButton.setText("Clear messages");
	clearMessagesButton.move(startButton.x(), messages.y() + 5.5*grid.y());
	connect(&clearMessagesButton, &QPushButton::clicked, this, &ProcessTab::clearMessages);

	std::thread runnerWatchdogThread(&ProcessTab::runnerWatchdog, this);
	runnerWatchdogThread.detach();
}

void ProcessTab::runnerWatchdog() {
	QString validationCommand;
	while (true) {
		std::this_thread::sleep_for(std::chrono::milliseconds(100));
		QMetaObject::invokeMethod(&startButton, "setEnabled", Qt::QueuedConnection, Q_ARG(bool, !runner.isRunning()));
		QMetaObject::invokeMethod(&stopButton, "setEnabled", Qt::QueuedConnection, Q_ARG(bool, runner.isRunning()));
		if (runner.awaitingValidation(validationCommand)) {
			QMetaObject::invokeMethod(&nextCommandEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, validationCommand));
			QMetaObject::invokeMethod(&validateButton, "setEnabled", Qt::QueuedConnection, Q_ARG(bool, true));
		}

	}
}

void ProcessTab::startProcess() {
	std::vector<std::tuple<int, QString, QString, Process *>> * processes = new std::vector<std::tuple<int, QString, QString, Process*>>;
	for (SlotLL * slot : slotsCassette) {
		if (slot->isActive()) processes->push_back({slot->getNumber(), slot->getProcessName(), slot->getFileName(), slot->getProcess()});
	}
	runner.setProcesses(processes);
	runner.start();
}

void ProcessTab::stopProcess() {
	runner.stop();
}

void ProcessTab::validateCommand() {
	runner.validate();
	validateButton.setEnabled(false);
	nextCommandEdit.setText("");
}

void ProcessTab::clearMessages() {
	while (messages.count() != 0) {
		auto item = messages.takeItem(0);
		qDebug() << "removing" << item->text();
		delete item;
	}
}
