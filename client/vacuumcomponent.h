/*
 * Copyright (c) 2019-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef VACUUMCOMPONENT_H
#define VACUUMCOMPONENT_H

#include <QWidget>
#include <QtSvg>
#include <QMouseEvent>

#include "vacuumcomponentlabel.h"
#include "common/states.h"

extern "C" {
#include "client/client.h"
}

class VacuumComponent: public QWidget {
	Q_OBJECT
private:
	QWidget * parent;
	struct client_workspace * c_ws;
	component_states state;
	bool isPressed;
	QSvgWidget stateOn, stateOffing, stateOning, stateOff, stateUndef;
	const QString filename;
	const QString onColor, offingColor, oningColor, offColor, undefColor;
	const QString style = QString("border: 2px solid black; background: %1;");
	const QString labelStyle = QString("color: %1;");//border: 1px solid black;");
	bool (*callbackFunc)(struct client_workspace *, char, void *);
	void * callbackParam;
public:
	VacuumComponent();
	VacuumComponent(const VacuumComponent &);
	VacuumComponent(QWidget *, struct client_workspace *, const QString &, bool (*)(struct client_workspace *, char, void *), void * = nullptr);
	VacuumComponent(QWidget *, struct client_workspace *, int, int, const QString &, const QString &, const QString &, const QString &, const QString &, bool (*)(struct client_workspace *, char, void *), void * = nullptr);
	~VacuumComponent();

	std::vector<VacuumComponentLabel *> labels;
	void setIcon(component_states);
	void setPressed(bool);
	void setState(component_states);
	void setState(int8_t);
	component_states getState();
	int addLabel(const QString &, bool (*)(struct client_workspace *, void *), void *);
	int addLabel(const QString &, bool (*)(struct client_workspace *, void *));
	int addLabel(const QString &);
	void setLabelGeometry(int, int, int, int, int, Qt::Alignment=Qt::AlignCenter);
//	void setLabelFontSize(int, int);
	void setLabelAlignment(int, Qt::Alignment);
	void setLabelColor(int, const QString &);
	Q_INVOKABLE void setLabelText(int, const QString);
	void * getCallbackParam();
	// TODO: When is the QPoint returned deleted ?
	QPoint center();
	bool outside(QMouseEvent *);
	void mousePressEvent(QMouseEvent *);
	void mouseReleaseEvent(QMouseEvent *);
	void mouseMoveEvent(QMouseEvent *);
};

Q_DECLARE_METATYPE(VacuumComponent)

#endif // VACUUMCOMPONENT_H
