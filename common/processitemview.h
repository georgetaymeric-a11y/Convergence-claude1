/*
 * Copyright (c) 2020-2023 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PROCESSITEMVIEW_H
#define PROCESSITEMVIEW_H

#include <QListWidget>
#include "processitem.h"

class ProcessItemView : public QListWidgetItem {
public:
	ProcessItem * processItem;
	ProcessItemView(ProcessItem *, QListWidget *, int);
	ProcessItemView(ProcessItem *, QListWidget *);
	void refreshText();
	QString getItemString();
	static QString getItemString(ProcessItem *);
};

#endif // PROCESSITEMVIEW_H
