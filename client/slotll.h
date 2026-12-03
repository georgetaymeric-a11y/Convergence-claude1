/*
 * Copyright (c) 2020-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef SLOTLL_H
#define SLOTLL_H

#include <QLabel>
#include <QCheckBox>
#include <QLineEdit>
#include <QPushButton>

#include "common/process.h"

class SlotLL: public QWidget {
	int number;
	QString fileName;
	QPoint center();
	QLabel nameLabel;
	QCheckBox enable;
	QLineEdit fileEdit;
	QPushButton loadButton;
	QLineEdit processNameEdit;
	Process * process;
public:
	explicit SlotLL(int, int, int, int, QWidget * = nullptr);
	~SlotLL();
	bool isActive();
	void load();
	Process * getProcess();
	int getNumber();
	const QString getProcessName();
	const QString & getFileName();
};

#endif // SLOTLL_H
