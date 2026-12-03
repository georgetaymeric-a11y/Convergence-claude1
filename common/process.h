/*
 * Copyright (c) 2020-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PROCESS_H
#define PROCESS_H

#include <QFile>
#include <QDomDocument>
#include <QMessageBox>

#include "processitem.h"

class Process {
public:
	std::vector<ProcessItem *> items;
	Process(QFile *);
	~Process();
	QString getXML();
};

#endif // PROCESS_H
