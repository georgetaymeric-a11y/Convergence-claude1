/*
 * Copyright (c) 2020-2025 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QMenuBar>
#include <QTabWidget>

#include "systemviewtab.h"
#include "processtab.h"
#include "waferhandlingtab.h"
#include "plasmapowertab.h"
#include "heatingtab.h"
#include "logtab.h"

extern "C" {
#include "common/convergence.h"
#include "client.h"
}

class MainWindow: public QMainWindow {
public:
	MainWindow(QWidget * parent = nullptr);
	void populate();
private:
	struct client_workspace * c_ws;
};

#endif // MAINWINDOW_H
