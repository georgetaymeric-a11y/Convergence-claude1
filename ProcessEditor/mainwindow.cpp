#include "mainwindow.h"

#include <QFileDialog>
#include <QDebug>

MainWindow::MainWindow(QWidget *parent):
        QMainWindow(parent), currentProcess(nullptr)
{
	config = get_configuration(CONFIG_FILE);
	if (config == NULL) exit(1);
}

MainWindow::~MainWindow() {
}

void MainWindow::populate() {
	QToolBar * toolBar = addToolBar("test");
	toolBar->setMovable(false);
	QMenuBar * menuBar = new QMenuBar;
	QMenu * fileMenu = menuBar->addMenu(tr("&File"));
	QMenu * editMenu = menuBar->addMenu(tr("&Edit"));

	QApplication::instance()->setAttribute(Qt::AA_DontShowIconsInMenus, true);

	const QIcon newIcon = QIcon(":/icons/new_process.svg");
	QAction * newAct = new QAction(newIcon, tr("&New"), this);
	newAct->setShortcut(QKeySequence("Ctrl+N"));
	newAct->setStatusTip(tr("&New process"));
	connect(newAct, &QAction::triggered, this, &MainWindow::newProcess);
	editMenu->addAction(newAct);
	toolBar->addAction(newAct);

	const QIcon openIcon = QIcon(":/icons/open.svg");
	QAction * openAct = new QAction(openIcon, tr("&Open"), this);
	openAct->setShortcut(QKeySequence::Open);
	openAct->setStatusTip(tr("Open an existing file"));
	connect(openAct, &QAction::triggered, this, &MainWindow::openProcess);
	fileMenu->addAction(openAct);
	toolBar->addAction(openAct);

	const QIcon saveIcon = QIcon(":/icons/save.svg");
	QAction * saveAct = new QAction(saveIcon, tr("&Save"), this);
	saveAct->setShortcut(QKeySequence::Save);
	saveAct->setStatusTip(tr("&Save process"));
	connect(saveAct, &QAction::triggered, this, &MainWindow::saveProcess);
	fileMenu->addAction(saveAct);
	toolBar->addAction(saveAct);

	QAction * saveAsAct = new QAction(saveIcon, tr("&Save as"), this);
	saveAsAct->setShortcut(QKeySequence::SaveAs);
	saveAsAct->setStatusTip(tr("&Save process as"));
	connect(saveAsAct, &QAction::triggered, this, &MainWindow::saveAsProcess);
	fileMenu->addAction(saveAsAct);

	const QIcon newItemIcon = QIcon(":/icons/new_processitem.svg");
	QAction * newItemAct = new QAction(newItemIcon, tr("&Insert"), this);
	newItemAct->setShortcut(QKeySequence("Ctrl+I"));
	newItemAct->setStatusTip(tr("Insert process item"));
	connect(newItemAct, &QAction::triggered, this, &MainWindow::newProcessItem);
	editMenu->addAction(newItemAct);
	toolBar->addAction(newItemAct);

	const QIcon editIcon = QIcon(":/icons/edit.svg");
	QAction * editAct = new QAction(editIcon, tr("&Edit"), this);
	editAct->setShortcut(QKeySequence("Ctrl+E"));
	editAct->setStatusTip(tr("Edit process item"));
	connect(editAct, &QAction::triggered, this, &MainWindow::editProcessItem);
	editMenu->addAction(editAct);
	toolBar->addAction(editAct);

	const QIcon copyIcon = QIcon(":/icons/copy.svg");
	QAction * copyAct = new QAction(copyIcon, tr("&Copy"), this);
	copyAct->setShortcut(QKeySequence::Copy);
	copyAct->setStatusTip(tr("Copy process item(s)"));
	connect(copyAct, &QAction::triggered, this, &MainWindow::copyProcessItem);
	editMenu->addAction(copyAct);
	toolBar->addAction(copyAct);

	const QIcon pasteIcon = QIcon(":/icons/paste.svg");
	QAction * pasteAct = new QAction(pasteIcon, tr("&Paste"), this);
	pasteAct->setShortcut(QKeySequence::Paste);
	pasteAct->setStatusTip(tr("Paste clipboard"));
	connect(pasteAct, &QAction::triggered, this, &MainWindow::pasteProcessItem);
	editMenu->addAction(pasteAct);
	toolBar->addAction(pasteAct);

	const QIcon upIcon = QIcon(":/icons/arrow-up.svg");
	QAction * upAct = new QAction(upIcon, tr("&Up"), this);
	upAct->setShortcut(QKeySequence::MoveToPreviousPage);
	upAct->setStatusTip(tr("Move up process item(s)"));
	connect(upAct, &QAction::triggered, this, &MainWindow::upProcessItem);
	editMenu->addAction(upAct);
	toolBar->addAction(upAct);

	const QIcon downIcon = QIcon(":/icons/arrow-down.svg");
	QAction * downAct = new QAction(downIcon, tr("&Down"), this);
	downAct->setShortcut(QKeySequence::MoveToNextPage);
	downAct->setStatusTip(tr("Move down process item(s)"));
	connect(downAct, &QAction::triggered, this, &MainWindow::downProcessItem);
	editMenu->addAction(downAct);
	toolBar->addAction(downAct);

	const QIcon delIcon = QIcon(":/icons/trash.svg");
	QAction * delAct = new QAction(delIcon, tr("&Delete"), this);
	delAct->setShortcut(QKeySequence::Delete);
	delAct->setStatusTip(tr("Delete process item(s)"));
	connect(delAct, &QAction::triggered, this, &MainWindow::delProcessItem);
	editMenu->addAction(delAct);
	toolBar->addAction(delAct);

	setMenuBar(menuBar);

	mdiArea = new QMdiArea(this);
	setCentralWidget(mdiArea);
	connect(mdiArea, &QMdiArea::subWindowActivated, this, &MainWindow::setCurrentProcess);
}

void MainWindow::setCurrentProcess(QMdiSubWindow * window) {
	currentProcess = dynamic_cast<ProcessView *>(window);
}

void MainWindow::newProcess() {
	new ProcessView(mdiArea, nullptr, "", config);
}

void MainWindow::openProcess() {
	QString fileName = QFileDialog::getOpenFileName(this, "Open process file", QDir::homePath()+"/process", "XML process files (*.xml);;All Files (*)");
	if (fileName == nullptr) return;
	QFile * file = new QFile(fileName);
	QMessageBox msgBox;
	if (!file->open(QIODevice::ReadOnly)) {
		msgBox.setText("Unable to open file for reading");
		msgBox.exec();
		return;
	}
	new ProcessView(mdiArea, file, fileName, config);
	file->close();
	delete file;
}

void MainWindow::saveProcess() {
	if (currentProcess != nullptr) currentProcess->saveProcess();
}

void MainWindow::saveAsProcess() {
	if (currentProcess != nullptr) currentProcess->saveAsProcess();
}

void MainWindow::newProcessItem() {
	if (currentProcess != nullptr) currentProcess->newItem();
}

void MainWindow::editProcessItem() {
	if (currentProcess != nullptr) currentProcess->editItem(nullptr);
}

void MainWindow::copyProcessItem() {
	if (currentProcess != nullptr) currentProcess->copyItem();
}

void MainWindow::pasteProcessItem() {
	if (currentProcess != nullptr) currentProcess->pasteItem();
}

void MainWindow::upProcessItem() {
	if (currentProcess != nullptr) currentProcess->upItem();
}

void MainWindow::downProcessItem() {
	if (currentProcess != nullptr) currentProcess->downItem();
}

void MainWindow::delProcessItem() {
	if (currentProcess != nullptr) currentProcess->delItem();
}

