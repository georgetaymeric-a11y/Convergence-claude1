#include "logtab.h"

#include "grid.h"

LogTab::LogTab(struct client_workspace * c_ws, QWidget * parent) :
        QWidget(parent),
        c_ws(c_ws),
        customPlot(this),
        dsSelectBox(this),
        dsAddButton(this), dsDelButton(this),
        dsList(new QListView(this)),
        yLogCB("Y log scale", this),
        last_color(0)
{
	dsList->setGeometry(grid.x(), grid.y(), 4*grid.x(), 3*grid.y());
	dsList->setSelectionMode(QAbstractItemView::ExtendedSelection);
	dsListModel = new QStringListModel(nullptr);
	dsList->setModel(dsListModel);

	dsSelectBox.move(6*grid.x(), grid.y());
	dsSelectBox.setDuplicatesEnabled(false);
	struct data_source * ds = c_ws->ws->data_sources;
	while (ds != nullptr) {
		dsSelectBox.addItem(QString(ds->name));
		ds = ds->next;
	}

	dsAddButton.move(6*grid.x(), 2*grid.y());
	dsAddButton.setText("Add");
	connect(&dsAddButton, &QPushButton::clicked, this, &LogTab::dsAdd);
	dsDelButton.move(6*grid.x(), 3*grid.y());
	dsDelButton.setText("Remove");
	connect(&dsDelButton, &QPushButton::clicked, this, &LogTab::dsDel);

	yLogCB.move(grid.x(), 5*grid.y());
	connect(&yLogCB, &QCheckBox::stateChanged, this, &LogTab::yLog);

	customPlot.setGeometry(grid.x(), yLogCB.y() + 0.5*grid.y(), 40*grid.x(), 11*grid.y());
	QSharedPointer<QCPAxisTickerDateTime> dateTicker(new QCPAxisTickerDateTime);
	dateTicker->setDateTimeFormat("dd/MM/yyyy\nHH:mm");
	customPlot.xAxis->setTicker(dateTicker);
	customPlot.setAutoAddPlottableToLegend(true);
	customPlot.legend->setVisible(true);
	customPlot.replot();
	std::thread updateLogThread(&LogTab::updateLog, this);
	updateLogThread.detach();
}

LogTab::~LogTab() {
	delete dsList;
}

void LogTab::dsAdd() {
	QString current = dsSelectBox.currentText();
	for (QString item : dsListModel->stringList()) if (item.compare(current) == 0) return;
	dsListModel->insertRows(dsListModel->rowCount(), 1);
	QModelIndex index = dsListModel->index(dsListModel->rowCount() - 1, 0);
	dsListModel->setData(index, current);
	graphs.emplace(current, customPlot.addGraph());
	QPen pen;
	pen.setStyle(Qt::SolidLine);
	pen.setWidth(2);
	pen.setColor(palette[last_color++%palette.size()]);
	graphs.at(current)->setName(current);
	graphs.at(current)->setPen(pen);
}

void LogTab::dsDel() {
	QList<QModelIndex> selectedItems = dsList->selectionModel()->selectedIndexes();
	vector<int> oldIndices;
	for (auto item : selectedItems) oldIndices.push_back(item.row());
	sort(oldIndices.begin(), oldIndices.end());
	for (auto i = oldIndices.rbegin(); i != oldIndices.rend(); i++) {
		QString current = dsListModel->index(*i).data().toString();
		customPlot.removeGraph(graphs.at(current));
		graphs.erase(current);
		dsListModel->removeRow(*i);
	}
}

void LogTab::updateLog() {
	while (1) {
		double now = QDateTime::currentDateTime().toTime_t();
		struct data_source * ds = c_ws->ws->data_sources;
		while (ds != nullptr) {
			for (QString item : dsListModel->stringList()) {
				if (!item.compare(ds->name)) graphs.at(item)->addData(now, *((float*)ds->data_target));
			}
			ds = ds->next;
		}
		customPlot.rescaleAxes();
		QMetaObject::invokeMethod(&customPlot, "replot", Qt::QueuedConnection);
		sleep(1);
	}
}

void LogTab::yLog() {
	if (yLogCB.isChecked())	customPlot.yAxis->setScaleType(QCPAxis::stLogarithmic);
	else customPlot.yAxis->setScaleType(QCPAxis::stLinear);
	QMetaObject::invokeMethod(&customPlot, "replot", Qt::QueuedConnection);
}
