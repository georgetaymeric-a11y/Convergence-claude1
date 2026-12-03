#include <QApplication>
#include <sys/signal.h>
#include "mainwindow.h"

int main(int argc, char *argv[]) {
	setbuf(stdout, nullptr);
	signal(SIGPIPE, SIG_IGN);
	qSetMessagePattern("%{time yyyy-MM-dd hh:mm:ss.zzz} | %{function} [%{file}(%{line})] | %{message}");
	QApplication app(argc, argv);
	app.setFont(QFont("Helvetica", 15));
	app.setStyleSheet("QPushButton {padding-left: 10px; padding-right: 10px; padding-top: 5px; padding-bottom: 5px;}");
	MainWindow w;
	w.populate();
	w.show();

	return app.exec();
}
