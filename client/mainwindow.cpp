#include "mainwindow.h"

#include "grid.h"

MainWindow::MainWindow(QWidget *parent): QMainWindow(parent) {
	c_ws = init_client();
}

void MainWindow::populate() {
	QTabWidget * tabs = new QTabWidget(this);
	SystemViewTab * systemViewTab = new SystemViewTab(c_ws, tabs);
	ProcessTab * processTab;
	try {
		processTab = new ProcessTab(c_ws, tabs);
	} catch (const QString & message) {
		QMessageBox::critical(this, "Error", message);
		exit(1);
	}

	WaferHandlingTab * robotTab = new WaferHandlingTab(c_ws, tabs);
	PlasmaPowerTab * plasmaTab = new PlasmaPowerTab(c_ws, tabs);
	HeatingTab * heatTab = new HeatingTab(c_ws, tabs);
	LogTab * logTab = new LogTab(c_ws, tabs);


	QMenuBar * menuBar = new QMenuBar;
	QMenu * fileMenu = new QMenu("&File", this);
	fileMenu->addAction("E&xit");
	menuBar->addMenu(fileMenu);
	setMenuBar(menuBar);

	//showFullScreen();
	//setGeometry(1700, 800, 42*grid.x(), 25*grid.y());
	setGeometry(0, 100, 42*grid.x(), 25*grid.y());

	tabs->addTab(systemViewTab, "System view");
	tabs->addTab(processTab, "Process");
	tabs->addTab(robotTab, "Wafer handling");
	tabs->addTab(plasmaTab, "Plasma power");
	tabs->addTab(heatTab, "Heating");
	tabs->addTab(logTab, "Logging");
	tabs->setCurrentIndex(0);

	setCentralWidget(tabs);

	setWindowTitle("Convergence client");

	//systemViewTab->show();
}
