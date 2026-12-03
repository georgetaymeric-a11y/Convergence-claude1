/*
 * Copyright (c) 2020-2024 Miguel Rubio-Roy, SPINTEC UMR8191, CNRS, CEA
 * All rights reserved
 */

#ifndef PROCESSVIEW_H
#define PROCESSVIEW_H

#include <QApplication>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QListWidget>
#include <QListWidgetItem>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QKeyEvent>
#include <QAbstractItemView>

#include "process.h"
#include "processitemview.h"

extern "C" {
#include "config_parser.h"
}

class ProcessView : public QMdiSubWindow {
	QListWidget * list;
	QString fileName;
	Process process;
	struct config_workspace * config;
	bool modified;
	std::vector<ProcessItemView *> clipboard;
public:
	ProcessView(QMdiArea *, QFile *, QString, struct config_workspace *);
	~ProcessView();
	void closeEvent(QCloseEvent *);
	QString getFileName();
	void setModified(bool);
	void saveProcess(const QString);
	void saveProcess();
	void saveAsProcess();
	void newItem();
	void editItem(QListWidgetItem *);
	void keyPressEvent(QKeyEvent *);
	void copyItem();
	void pasteItem();
	void upItem();
	void downItem();
	void delItem();
};

#endif // PROCESSVIEW_H
