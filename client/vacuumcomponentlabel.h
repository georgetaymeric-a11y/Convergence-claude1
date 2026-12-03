/*
 * Copyright (c) 2022-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef VACUUMCOMPONENTLABEL_H
#define VACUUMCOMPONENTLABEL_H

#include <QLabel>
#include <QMouseEvent>
#include <QDebug>

class VacuumComponentLabel: public QLabel {
	struct client_workspace * c_ws;
	bool (*callbackFunc)(struct client_workspace *, void *);
	void * callbackParam;
public:
	VacuumComponentLabel(QWidget *, struct client_workspace *);
	void setCallback(bool (*)(struct client_workspace *, void *), void *);
	bool outside(QMouseEvent *);
	void mouseReleaseEvent(QMouseEvent *);
};

#endif // VACUUMCOMPONENTLABEL_H

