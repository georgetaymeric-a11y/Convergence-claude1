#include "slotll.h"

#include <QFileDialog>
#include <QDebug>

#include "grid.h"

SlotLL::SlotLL(int number, int x, int y, int width, QWidget * parent):
        QWidget(parent), number(number), nameLabel(parent), enable(parent), fileEdit(parent), loadButton(parent), processNameEdit(parent), process(nullptr)
{
	nameLabel.setText(QString::asprintf("%c", 'A'+number-1));
	nameLabel.move(x, y);

	enable.move(nameLabel.x() + grid.x(), y + 4);

	fileEdit.setFixedWidth(width);
	fileEdit.move(enable.x() + grid.x(), y);
	fileEdit.setEnabled(false);

	loadButton.move(fileEdit.x() + width + grid.x(), y);
	loadButton.setText("Load");
	loadButton.setFixedWidth(2*grid.x());
	connect(&loadButton, &QPushButton::clicked, this, &SlotLL::load);

	processNameEdit.move(loadButton.x() + 3*grid.x(), y);
	processNameEdit.setFixedWidth(3*grid.x());
}

SlotLL::~SlotLL() {
	if (process != nullptr) delete process;
}

QPoint SlotLL::center() {
	return mapToGlobal(rect().center());
}

void SlotLL::load() {
	QString processFileName = QFileDialog::getOpenFileName(this, "Select process file", "/home/spintec-depot/process", "XML files (*.xml);;All files (*.*)");
	if (processFileName.isNull()) return;
	QFile processFile(processFileName);
	if (process != nullptr) delete process;
	process = new Process(&processFile);
	fileName = processFileName;
	fileEdit.setText(processFileName);
}

Process * SlotLL::getProcess() {
	return process;
}

int SlotLL::getNumber() {
	return number;
}

const QString SlotLL::getProcessName() {
	return processNameEdit.text();

}

const QString & SlotLL::getFileName() {
	return fileName;

}

bool SlotLL::isActive() {
	return enable.isChecked();
}
