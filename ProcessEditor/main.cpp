#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[]) {
	setbuf(stdout, nullptr);
	QApplication a(argc, argv);
	MainWindow * w = new MainWindow();
	w->populate();
	w->show();
	return a.exec();
}
