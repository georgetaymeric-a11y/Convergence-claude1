/*
 * Copyright (c) 2021-2022 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef LOGTAB_H
#define LOGTAB_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QListView>
#include <QStringListModel>
#include <QCheckBox>

#include "qcustomplot-source/qcustomplot.h"

#include "client/client.h"

using namespace std;

class LogTab : public QWidget {
public:
	LogTab(struct client_workspace *, QWidget *parent = nullptr);
	~LogTab();
private:
	struct client_workspace * c_ws;

	QCustomPlot customPlot;
	map<QString, QCPGraph*> graphs;
	QComboBox dsSelectBox;
	QPushButton dsAddButton, dsDelButton;
	QListView * dsList;
	QStringListModel * dsListModel;
	QCheckBox yLogCB;
	int last_color;
	vector<QColor> palette = {QColor(31,119,180),
	                          QColor(255,127,14),
	                          QColor(44,160,44),
	                          QColor(214,39,40),
	                          QColor(148,103,189),
	                          QColor(140,86,75),
	                          QColor(227,119,194),
	                          QColor(127,127,127),
	                          QColor(188,189,34),
	                          QColor(23,190,207)};

	void dsAdd();
	void dsDel();
	void updateLog();
	void yLog();
};

#endif // LOGTAB_H
