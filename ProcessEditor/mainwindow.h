/*
 * Copyright (c) 2020-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMenuBar>
#include <QMdiArea>
#include <QToolBar>

extern "C" {
#include "config_parser.h"
}

#include <processview.h>

class MainWindow : public QMainWindow
{
	Q_OBJECT
	ProcessView * currentProcess;
	QMdiArea * mdiArea;
	struct config_workspace * config;
public:
	MainWindow(QWidget *parent = nullptr);
	~MainWindow();
	void setCurrentProcess(QMdiSubWindow *);
	void populate();
	void newProcess();
	void openProcess();
	void saveProcess();
	void saveAsProcess();
	void newProcessItem();
	void editProcessItem();
	void copyProcessItem();
	void pasteProcessItem();
	void upProcessItem();
	void downProcessItem();
	void delProcessItem();
};
#endif // MAINWINDOW_H
