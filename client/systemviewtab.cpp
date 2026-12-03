#include "client/systemviewtab.h"

#include <iostream>
#include <thread>
#include <chrono>

#include <QInputDialog>

using namespace std::chrono_literals;

#include "grid.h"

extern "C" {
#include "client/shutterclient.h"
}

SystemViewTab::SystemViewTab(struct client_workspace * c_ws, QWidget * parent):
        QWidget(parent),
        c_ws(c_ws),
        sputtSources(c_ws->nb_sputt_sources)
{
	createVC();

	std::thread updateUIRIOThread(&SystemViewTab::updateUIPlasmaPower, this);
	updateUIRIOThread.detach();
	std::thread updateUIControllerThread(&SystemViewTab::updateUIController, this);
	updateUIControllerThread.detach();
	std::thread updateUIMFCThread(&SystemViewTab::updateUIMFC, this);
	updateUIMFCThread.detach();
	std::thread updateUIShuttersThread(&SystemViewTab::updateUIShutters, this);
	updateUIShuttersThread.detach();
	std::thread updateWaferHandlingThread(&SystemViewTab::updateWaferHandling, this);
	updateWaferHandlingThread.detach();

	//QVBoxLayout * mainLayout = new QVBoxLayout;
	//setLayout(mainLayout);
	ps_water_flow_max = get_float_value_config(c_ws->ws->config, "plasma_source_water_flow_max");
	ps_water_flow_min = get_float_value_config(c_ws->ws->config, "plasma_source_water_flow_min");
}

SystemViewTab::~SystemViewTab() {}


void SystemViewTab::connectVC(VacuumComponent * from, VacuumComponent * to, bool firstAlongY, QPoint origOffset, QPoint destOffset) {
	painter->setPen(QPen(Qt::black, 2));
	QPoint start = from->mapToGlobal(from->rect().center()) + origOffset;
	QPoint end = to->mapToGlobal(to->rect().center()) + destOffset;
	if (start.x() == end.x() || start.y() == end.y()) {
		painter->drawLine(mapFromGlobal(start), mapFromGlobal(end));
	} else {
		QPoint middle;
		if (firstAlongY) {
			middle = QPoint(start.x(), end.y());
		} else {
			middle = QPoint(end.x(), start.y());
		}
		painter->drawLine(mapFromGlobal(start), mapFromGlobal(middle));
		painter->drawLine(mapFromGlobal(middle), mapFromGlobal(end));
	}
}

void SystemViewTab::line(QPoint globalStart, QPoint displ) {
	painter->drawLine(mapFromGlobal(globalStart), mapFromGlobal(globalStart) + displ);
}

void SystemViewTab::paintEvent(QPaintEvent *) {
	QPoint connectToChamber = QPoint(0, -1.5*grid.y());
	const int offset = 3;
	painter = new QPainter(this);

	// Load-lock
	painter->setPen(QPen(Qt::black, 2));
	painter->drawRect(3*grid.x(), grid.y(), 8*grid.x()-offset, 4*grid.y()-offset);
	line(llGauge->center(), connectToChamber);
	line(llToCryoValve->center(), connectToChamber);
	line(llToPrimValve->center(), connectToChamber);
	line(llVentValve->center(), connectToChamber);
	line(llVentValve->center(), QPoint(0, 1.5*grid.y()));
	connectVC(llCryoPump, llCryoVentValve, false);
	line(llCryoVentValve->center(), QPoint(0, 1.5*grid.y()));
	connectVC(llToCryoValve, llCryoPump);
	connectVC(llCryoPump, llCryoToPrimValve);
	connectVC(llCryoToPrimValve, systemToPrimPumpValve, true, QPoint(0, 0), QPoint(0, -grid.y()));
	connectVC(llToPrimValve, systemToPrimPumpValve, true, QPoint(0, 0), QPoint(0, -grid.y()));

	// Load-lock to Robot
	line(llToRobotValve->center(), QPoint(-grid.x(), 0));
	line(llToRobotValve->center(), QPoint(grid.x(), 0));

	// Robot
	painter->setPen(QPen(Qt::black, 2));
	painter->drawRect(13*grid.x(), grid.y(), 8*grid.x()-offset, 4*grid.y()-offset);
	line(robotGauge->center(), connectToChamber);
	line(robotToCryoValve->center(), connectToChamber);
	line(robotToPrimValve->center(), connectToChamber);
	line(robotVentValve->center(), connectToChamber);
	line(robotVentValve->center(), QPoint(0, 1.5*grid.y()));
	connectVC(robotCryoPump, robotCryoVentValve, false);
	line(robotCryoVentValve->center(), QPoint(0, 1.5*grid.y()));
	connectVC(robotToCryoValve, robotCryoPump);
	connectVC(robotCryoPump, robotCryoToPrimValve);
	connectVC(robotCryoToPrimValve, systemToPrimPumpValve);
	connectVC(robotToPrimValve, systemToPrimPumpValve, true, QPoint(0, 0), QPoint(0, -grid.y()));

	// Load-lock to Robot
	line(robotToSputtValve->center(), QPoint(-grid.x(), 0));
	line(robotToSputtValve->center(), QPoint(grid.x(), 0));

	// Sputtering
	painter->setPen(QPen(Qt::black, 2));
	painter->drawRect(23*grid.x(), grid.y(), 12.5*grid.x()-offset, 4*grid.y()-offset);
	line(sputtGauge->center(), connectToChamber);
	line(sputtCapGauge->center(), connectToChamber);
	line(sputtToCryoValve->center(), connectToChamber);
	line(sputtToPrimValve->center(), connectToChamber);
	line(sputtVentValve->center(), connectToChamber);
	line(sputtVentValve->center(), QPoint(0, 1.5*grid.y()));
	connectVC(sputtCryoPump, sputtCryoVentValve, false);
	line(sputtCryoVentValve->center(), QPoint(0, 1.5*grid.y()));
	connectVC(sputtCapGauge, sputtToCryoValve);
	connectVC(sputtToCryoValve, sputtCryoPump);
	connectVC(sputtCryoPump, sputtCryoToPrimValve);
	connectVC(sputtCryoToPrimValve, systemToPrimPumpValve, true, QPoint(0, 0), QPoint(0, -grid.y()));
	connectVC(sputtToPrimValve, systemToPrimPumpValve, true, QPoint(0, 0), QPoint(0, -grid.y()));

	connectVC(primGauge, systemToPrimPumpValve, false);
	connectVC(systemToPrimPumpValve, primPump, true);//, QPoint(0, 0), QPoint(0, -grid.y()));

	// Gases
	line(sputtToArValve->center(), QPoint(-1.5*grid.x(), 0));
	connectVC(sputtToArValve, ArMFC, false);
	line(ArMFC->center(), QPoint(1.5*grid.x(), 0));
	line(sputtToO2Valve->center(), QPoint(-1.5*grid.x(), 0));
	connectVC(sputtToO2Valve, O2MFC, false);
	line(O2MFC->center(), QPoint(1.5*grid.x(), 0));
	line(sputtToN2Valve->center(), QPoint(-1.5*grid.x(), 0));
	connectVC(sputtToN2Valve, N2MFC, false);
	line(N2MFC->center(), QPoint(1.5*grid.x(), 0));

	delete painter;
}

bool setN2FlowDialog(struct client_workspace * c_ws, void * param) {
	VacuumComponent * me = (VacuumComponent *) param;
	bool ok;
	double flow = QInputDialog::getDouble(me, "Required parameters", "Flow (sccm):", 0, -__DBL_MAX__, __DBL_MAX__, 2, &ok);
	if (ok) return sputtN2MFCChangeFlow(c_ws, flow);
	else return true;
}

bool setArFlowDialog(struct client_workspace * c_ws, void * param) {
	VacuumComponent * me = (VacuumComponent *) param;
	bool ok;
	double flow = QInputDialog::getDouble(me, "Required parameters", "Flow (sccm):", 0, -__DBL_MAX__, __DBL_MAX__, 2, &ok);
	if (ok) return sputtArMFCChangeFlow(c_ws, flow);
	else return true;
}

bool setO2FlowDialog(struct client_workspace * c_ws, void * param) {
	VacuumComponent * me = (VacuumComponent *) param;
	bool ok;
	double flow = QInputDialog::getDouble(me, "Required parameters", "Flow (sccm):", 0, -__DBL_MAX__, __DBL_MAX__, 2, &ok);
	if (ok) return sputtO2MFCChangeFlow(c_ws, flow);
	else return true;
}

bool setZeroN2FlowDialog(struct client_workspace * c_ws, char, void * param) {
	QWidget * me = (QWidget *) param;
	QMessageBox::StandardButton res = QMessageBox::question(me, "Confirmation", "Do you agree to proceed with zeroing the N<sub>2</sub> MFC?", QMessageBox::Yes | QMessageBox::No);
	if (res == QMessageBox::Yes) return sputtN2MFCZeroFlow(c_ws);
	return true;
}

bool setZeroArFlowDialog(struct client_workspace * c_ws, char, void * param) {
	QWidget * me = (QWidget *) param;
	QMessageBox::StandardButton res = QMessageBox::question(me, "Confirmation", "Do you agree to proceed with zeroing the Ar MFC?", QMessageBox::Yes | QMessageBox::No);
	if (res == QMessageBox::Yes) return sputtArMFCZeroFlow(c_ws);
	return true;
}

bool setZeroO2FlowDialog(struct client_workspace * c_ws, char, void * param) {
	QWidget * me = (QWidget *) param;
	QMessageBox::StandardButton res = QMessageBox::question(me, "Confirmation", "Do you agree to proceed with zeroing the O<sub>2</sub> MFC?", QMessageBox::Yes | QMessageBox::No);
	if (res == QMessageBox::Yes) return sputtO2MFCZeroFlow(c_ws);
	return true;
}

bool setVATTargetPDialog(struct client_workspace * c_ws, void * param) {
	VacuumComponent * me = (VacuumComponent *) param;
	bool ok;
	double p = QInputDialog::getDouble(me, "Required parameters", "Target pressure (hPa):", 0, -__DBL_MAX__, __DBL_MAX__, 4, &ok);
	if (ok) return sputtVATTargetPChange(c_ws, p);
	else return true;
}

bool setVATTargetApertureDialog(struct client_workspace * c_ws, void * param) {
	VacuumComponent * me = (VacuumComponent *) param;
	bool ok;
	double aperture = QInputDialog::getDouble(me, "Required parameters", "Target aperture (%):", 0, 0, 100, 1, &ok);
	if (ok) return sputtVATTargetApertureChange(c_ws, aperture);
	else return true;
}

bool setZeroCapGaugeDialog(struct client_workspace * c_ws, char, void * param) {
	QWidget * me = (QWidget *) param;
	QMessageBox::StandardButton res = QMessageBox::question(me, "Confirmation", "Do you agree to proceed with zeroing the capacitive gauge?", QMessageBox::Yes | QMessageBox::No);
	if (res == QMessageBox::Yes) return sputtCapGaugeZero(c_ws, 0, nullptr);
	return true;
}

bool setPowerDialog(struct client_workspace * c_ws, void * param) {
	VacuumComponent * me = (VacuumComponent *) param;
	bool ok;
	void * callbackParam = me->getCallbackParam();
	uint8_t source = *((int*) callbackParam) + 1;
	uint8_t ps = QInputDialog::getInt(me, "Required parameters", "Power supply number:", 1, 1, get_nb_ppclient(c_ws->ppclient_ws), 1, &ok);
	if (ok) return set_power_prclient(c_ws->prclient_ws, source, ps);
	else return true;
}

void SystemViewTab::action(QWidget * widget, void (*function)(struct client_workspace *)) {
	function(c_ws);
	QMetaObject::invokeMethod(widget, [=](){ widget->setEnabled(true); }, Qt::QueuedConnection);
}

void SystemViewTab::actionInThread(QWidget * widget, void (*function)(struct client_workspace *)) {
	widget->setEnabled(false);
	std::thread launcher(&SystemViewTab::action, this, widget, function);
	launcher.detach();
}

void SystemViewTab::createVC() {
	actionsBox = new QWidget(this);
	actionsBox->setGeometry(9.5*grid.x(), 9*grid.y(), 30*grid.x(), 10*grid.y());

	// Load-lock
	llGauge = new VacuumComponent(this, c_ws, QString(":/images/gauge"), llGaugeChangeState);
	llGauge->move(3.5*grid.x(), 6*grid.y());
	llGauge->addLabel("0.00 × 10<sup>-7</sup> hPa");
	llGauge->setLabelGeometry(0, -2.25*grid.x(), 0, 3*grid.x(), grid.y());
	llGauge->setLabelAlignment(0, Qt::AlignRight | Qt::AlignVCenter);

	llToCryoValve = new VacuumComponent(this, c_ws, ":/images/valve_gate_V", llToCryoValveChangeState);
	llToCryoValve->move(llGauge->pos().x() + 2*grid.x(), llGauge->pos().y());

	llCryoPump = new VacuumComponent(this, c_ws, ":/images/pump_cryo", llCryoPumpChangeState);
	llCryoPump->move(llToCryoValve->pos().x(), llToCryoValve->pos().y() + 2*grid.y());
	llCryoPump->addLabel("300 K");
	llCryoPump->setLabelGeometry(0, 1.75*grid.x(), 0, 2*grid.x(), grid.y());
	llCryoPump->setLabelAlignment(0, Qt::AlignLeft | Qt::AlignVCenter);

	llCryoToPrimValve = new VacuumComponent(this, c_ws, ":/images/valve_V", llCryoToPrimValveChangeState);
	llCryoToPrimValve->move(llToCryoValve->pos().x(), llCryoPump->pos().y() + 2*grid.y());

	llToPrimValve = new VacuumComponent(this, c_ws, ":/images/valve_V", llToPrimValveChangeState);
	llToPrimValve->move(llToCryoValve->pos().x() + 2*grid.x(), llToCryoValve->pos().y());

	llVentValve = new VacuumComponent(this, c_ws, ":/images/valve_V", llVentValveChangeState);
	llVentValve->move(llToPrimValve->pos().x() + 2*grid.x(), llToPrimValve->pos().y());
	llVentValve->addLabel("N<sub>2</sub>");
	llVentValve->setLabelGeometry(0, 0, 2*grid.y(), 3*grid.x(), grid.y());

	llCryoGauge = new VacuumComponent(this, c_ws, QString(":/images/gauge"), llCryoGaugeChangeState);
	llCryoGauge->move(llCryoPump->x() - 2*grid.x(), llCryoPump->y());
	llCryoGauge->addLabel("0.00 × 10<sup>-3</sup> hPa");
	llCryoGauge->setLabelGeometry(0, -2.25*grid.x(), 0, 3*grid.x(), grid.y());
	llCryoGauge->setLabelAlignment(0, Qt::AlignRight | Qt::AlignVCenter);

	llCryoVentValve = new VacuumComponent(this, c_ws, ":/images/valve_V", llCryoVentValveChangeState);
	llCryoVentValve->move(llCryoPump->pos().x() - 2*grid.x(), llCryoPump->pos().y() + 2*grid.y());
	llCryoVentValve->addLabel("N<sub>2</sub>");
	llCryoVentValve->setLabelGeometry(0, 0, 2*grid.y(), 3*grid.x(), grid.y());

	llVentButton = new QPushButton("Vent", actionsBox);
	llVentButton->move(0, 0);
	connect(llVentButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &llVent); });

	llPumpDownButton = new QPushButton("Pump down", actionsBox);
	llPumpDownButton->move(llVentButton->x(), grid.y());
	connect(llPumpDownButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &llPumpDown); });

	llCryoCoolDownButton = new QPushButton("Cryo cool down", actionsBox);
	llCryoCoolDownButton->move(llVentButton->x(), 2*grid.y());
	connect(llCryoCoolDownButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &llCryoCoolDown); });

	llCryoHeatUpButton = new QPushButton("Cryo heat up", actionsBox);
	llCryoHeatUpButton->move(llVentButton->x(), 3*grid.y());
	connect(llCryoHeatUpButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &llCryoHeatUp); });

	// Load-lock to Robot
	llToRobotValve = new VacuumComponent(this, c_ws, ":/images/valve_gate", llToRobotValveChangeState);
	llToRobotValve->move(llVentValve->x() + 2*grid.x(), 2.5*grid.y());

	// Robot
	robotGauge = new VacuumComponent(this, c_ws, ":/images/gauge", robotGaugeChangeState);
	robotGauge->move(13.5*grid.x(), 6*grid.y());
	robotGauge->addLabel("0.00 × 10<sup>-7</sup> hPa");
	robotGauge->setLabelGeometry(0, -2.25*grid.x(), 0, 3*grid.x(), grid.y());
	robotGauge->setLabelAlignment(0, Qt::AlignRight | Qt::AlignVCenter);

	robotToCryoValve = new VacuumComponent(this, c_ws, ":/images/valve_gate_V", robotToCryoValveChangeState);
	robotToCryoValve->move(robotGauge->pos().x() + 2*grid.x(), robotGauge->pos().y());

	robotCryoPump = new VacuumComponent(this, c_ws, ":/images/pump_cryo", robotCryoPumpChangeState);
	robotCryoPump->move(robotToCryoValve->pos().x(), robotToCryoValve->pos().y() + 2*grid.y());
	robotCryoPump->addLabel("300 K");
	robotCryoPump->setLabelGeometry(0, 1.75*grid.x(), 0, 2*grid.x(), grid.y());
	robotCryoPump->setLabelAlignment(0, Qt::AlignLeft | Qt::AlignVCenter);

	robotCryoToPrimValve = new VacuumComponent(this, c_ws, ":/images/valve_V", robotCryoToPrimValveChangeState);
	robotCryoToPrimValve->move(robotToCryoValve->pos().x(), robotCryoPump->pos().y() + 2*grid.y());

	robotToPrimValve = new VacuumComponent(this, c_ws, ":/images/valve_V", robotToPrimValveChangeState);
	robotToPrimValve->move(robotToCryoValve->pos().x() + 2*grid.x(), robotToCryoValve->pos().y());

	robotVentValve = new VacuumComponent(this, c_ws, ":/images/valve_V", robotVentValveChangeState);
	robotVentValve->move(robotToPrimValve->pos().x() + 2*grid.x(), robotToPrimValve->pos().y());
	robotVentValve->addLabel("N<sub>2</sub>");
	robotVentValve->setLabelGeometry(0, 0, 2*grid.y(), 3*grid.x(), grid.y());

	robotCryoGauge = new VacuumComponent(this, c_ws, QString(":/images/gauge"), llCryoGaugeChangeState);
	robotCryoGauge->move(robotCryoPump->x() - 2*grid.x(), robotCryoPump->y());
	robotCryoGauge->addLabel("0.00 × 10<sup>-3</sup> hPa");
	robotCryoGauge->setLabelGeometry(0, -2.25*grid.x(), 0, 3*grid.x(), grid.y());
	robotCryoGauge->setLabelAlignment(0, Qt::AlignRight | Qt::AlignVCenter);

	robotCryoVentValve = new VacuumComponent(this, c_ws, ":/images/valve_V", robotCryoVentValveChangeState);
	robotCryoVentValve->move(robotCryoPump->pos().x() - 2*grid.x(), robotCryoPump->pos().y() + 2*grid.y());
	robotCryoVentValve->addLabel("N<sub>2</sub>");
	robotCryoVentValve->setLabelGeometry(0, 0, 2*grid.y(), 3*grid.x(), grid.y());

	robotVentButton = new QPushButton("Vent", actionsBox);
	robotVentButton->move(10*grid.x(), 0);
	connect(robotVentButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &robotVent); });

	robotPumpDownButton = new QPushButton("Pump down", actionsBox);
	robotPumpDownButton->move(robotVentButton->x(), grid.y());
	connect(robotPumpDownButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &robotPumpDown); });

	robotCryoCoolDownButton = new QPushButton("Cryo cool down", actionsBox);
	robotCryoCoolDownButton->move(robotVentButton->x(), 2*grid.y());
	connect(robotCryoCoolDownButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &robotCryoCoolDown); });

	robotCryoHeatUpButton = new QPushButton("Cryo heat up", actionsBox);
	robotCryoHeatUpButton->move(robotVentButton->x(), 3*grid.y());
	connect(robotCryoHeatUpButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &robotCryoHeatUp); });

	// Robot to Sputtering
	robotToSputtValve = new VacuumComponent(this, c_ws, ":/images/valve_gate", robotToSputtValveChangeState);
	robotToSputtValve->move(robotVentValve->x() + 2*grid.x(), 2.5*grid.y());

	// Sputtering
	sputtGauge = new VacuumComponent(this, c_ws, ":/images/gauge", sputtGaugeChangeState);
	sputtGauge->move(23.5*grid.x(), 6*grid.y());
	sputtGauge->addLabel("0.00 × 10<sup>-7</sup> hPa");
	sputtGauge->setLabelGeometry(0, -2.25*grid.x(), 0, 3*grid.x(), grid.y());
	sputtGauge->setLabelAlignment(0, Qt::AlignRight | Qt::AlignVCenter);

	sputtCapGauge = new VacuumComponent(this, c_ws, ":/images/gauge", setZeroCapGaugeDialog);
	sputtCapGauge->move(sputtGauge->pos().x() + 2.5*grid.x(), sputtGauge->pos().y());
	sputtCapGauge->addLabel("0.00 × 10<sup>-5</sup> hPa", setVATTargetPDialog);
	sputtCapGauge->setLabelGeometry(0, -grid.x(), grid.y(), 3*grid.x(), grid.y());
	sputtCapGauge->setLabelAlignment(0, Qt::AlignRight | Qt::AlignVCenter);

	sputtToCryoValve = new VacuumComponent(this, c_ws, ":/images/valve_gate_V", sputtToCryoValveChangeState);
	sputtToCryoValve->move(sputtGauge->pos().x() + 4*grid.x(), sputtGauge->pos().y());
	sputtToCryoValve->addLabel("0%", setVATTargetApertureDialog);
	sputtToCryoValve->setLabelGeometry(0, grid.x(), 0, grid.x(), grid.y());

	sputtCryoPump = new VacuumComponent(this, c_ws, ":/images/pump_cryo", sputtCryoPumpChangeState);
	sputtCryoPump->move(sputtToCryoValve->pos().x(), sputtToCryoValve->pos().y() + 2*grid.y());
	sputtCryoPump->addLabel("300 K");
	sputtCryoPump->setLabelGeometry(0, 1.75*grid.x(), 0, 2*grid.x(), grid.y());
	sputtCryoPump->setLabelAlignment(0, Qt::AlignLeft | Qt::AlignVCenter);

	sputtCryoToPrimValve = new VacuumComponent(this, c_ws, ":/images/valve_V", sputtCryoToPrimValveChangeState);
	sputtCryoToPrimValve->move(sputtCryoPump->pos().x(), sputtCryoPump->pos().y() + 2*grid.y());

	sputtToPrimValve = new VacuumComponent(this, c_ws, ":/images/valve_V", sputtToPrimValveChangeState);
	sputtToPrimValve->move(sputtToCryoValve->pos().x() + 2*grid.x(), sputtToCryoValve->pos().y());

	sputtVentValve = new VacuumComponent(this, c_ws, ":/images/valve_V", sputtVentValveChangeState);
	sputtVentValve->move(sputtToPrimValve->pos().x() + 2*grid.x(), sputtToPrimValve->pos().y());
	sputtVentValve->addLabel("N<sub>2</sub>");
	sputtVentValve->setLabelGeometry(0, 0, 2*grid.y(), 3*grid.x(), grid.y());

	sputtCryoGauge = new VacuumComponent(this, c_ws, QString(":/images/gauge"), llCryoGaugeChangeState);
	sputtCryoGauge->move(sputtCryoPump->x() - 2*grid.x(), sputtCryoPump->y());
	sputtCryoGauge->addLabel("0.00 × 10<sup>-3</sup> hPa");
	sputtCryoGauge->setLabelGeometry(0, -2.25*grid.x(), 0, 3*grid.x(), grid.y());
	sputtCryoGauge->setLabelAlignment(0, Qt::AlignRight | Qt::AlignVCenter);

	sputtCryoVentValve = new VacuumComponent(this, c_ws, ":/images/valve_V", sputtCryoVentValveChangeState);
	sputtCryoVentValve->move(sputtCryoPump->pos().x() - 2*grid.x(), sputtCryoPump->pos().y() + 2*grid.y());
	sputtCryoVentValve->addLabel("N<sub>2</sub>");
	sputtCryoVentValve->setLabelGeometry(0, 0, 2*grid.y(), 3*grid.x(), grid.y());

	sputtVentButton = new QPushButton("Vent", actionsBox);
	sputtVentButton->move(22*grid.x(), 0);
	connect(sputtVentButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &sputtVent); });

	sputtPumpDownButton = new QPushButton("Pump down", actionsBox);
	sputtPumpDownButton->move(sputtVentButton->x(), grid.y());
	connect(sputtPumpDownButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &sputtPumpDown); });

	sputtCryoCoolDownButton = new QPushButton("Cryo cool down", actionsBox);
	sputtCryoCoolDownButton->move(sputtVentButton->x(), 2*grid.y());
	connect(sputtCryoCoolDownButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &sputtCryoCoolDown); });

	sputtCryoHeatUpButton = new QPushButton("Cryo heat up", actionsBox);
	sputtCryoHeatUpButton->move(sputtVentButton->x(), 3*grid.y());
	connect(sputtCryoHeatUpButton, &QPushButton::clicked, this, [this]() { actionInThread(this->actionsBox, &sputtCryoHeatUp); });

	systemToPrimPumpValve = new VacuumComponent(this, c_ws, ":/images/valve_V", systemToPrimPumpValveChangeState);
	systemToPrimPumpValve->move(robotCryoToPrimValve->pos().x(), robotCryoToPrimValve->pos().y() + 5*grid.y());

	primGauge = new VacuumComponent(this, c_ws, QString(":/images/gauge"), primGaugeChangeState);
	primGauge->move(sputtToPrimValve->x() + grid.x(), systemToPrimPumpValve->y() - grid.y());
	primGauge->addLabel("0.00 × 10<sup>-3</sup> hPa");
	primGauge->setLabelGeometry(0, grid.x(), 0, 3*grid.x(), grid.y(), Qt::AlignLeft | Qt::AlignVCenter);

	primPump = new VacuumComponent(this, c_ws, ":/images/pump_roots", primPumpChangeState);
	primPump->move(systemToPrimPumpValve->pos().x(), systemToPrimPumpValve->pos().y() + 2*grid.y());
	primPump->addLabel("0 L/h");
	primPump->setLabelGeometry(0, 1.75*grid.x(), 0, 2*grid.x(), grid.y());
	primPump->setLabelAlignment(0, Qt::AlignLeft | Qt::AlignVCenter);

	cryoCompressor = new VacuumComponent(this, c_ws, ":/images/pump_cryo", cryoCompressorChangeState);
	cryoCompressor->move(llGauge->pos().x(), primPump->pos().y());
	cryoCompressor->addLabel("0 L/h");
	cryoCompressor->setLabelGeometry(0, 1.75*grid.x(), 0, 2*grid.x(), grid.y());
	cryoCompressor->setLabelAlignment(0, Qt::AlignLeft | Qt::AlignVCenter);
	cryoCompressor->addLabel("Cryo compressor");
	cryoCompressor->setLabelGeometry(1, -0.5*grid.x(), -grid.y(), 3*grid.x(), grid.y(), Qt::AlignLeft | Qt::AlignVCenter);

	// Gases

	sputtToArValve = new VacuumComponent(this, c_ws, ":/images/valve", sputtToArValveChangeState);
	sputtToArValve->move(36.5*grid.x(), 1*grid.y());
	sputtToArValve->addLabel("Ar");
	sputtToArValve->setLabelGeometry(0, 4*grid.x(), 0, grid.x(), grid.y());

	ArMFC = new VacuumComponent(this, c_ws, 1.8*grid.x(), 0.6*grid.y(), "#00C800", "#4B7C4D", "#4B7C4D", "#505050", "#B0B0B0", setZeroArFlowDialog, this);
	ArMFC->move(mapFromGlobal(sputtToArValve->center()).x() + grid.x(), mapFromGlobal(sputtToArValve->center()).y() - 0.3*grid.y());
	ArMFC->addLabel("0 sccm; 0 C", setArFlowDialog);
	ArMFC->setLabelGeometry(0, 0, 0.7*grid.y(), 3*grid.x(), 0.6*grid.y());

	sputtToO2Valve = new VacuumComponent(this, c_ws, ":/images/valve", sputtToO2ValveChangeState);
	sputtToO2Valve->move(sputtToArValve->x(), 2.5*grid.y());
	sputtToO2Valve->addLabel("O<sub>2</sub>");
	sputtToO2Valve->setLabelGeometry(0, 4*grid.x(), 0, grid.x(), grid.y());

	O2MFC = new VacuumComponent(this, c_ws, 1.8*grid.x(), 0.6*grid.y(), "#00C800", "#4B7C4D", "#4B7C4D", "#505050", "#B0B0B0", setZeroO2FlowDialog, this);
	O2MFC->move(mapFromGlobal(sputtToO2Valve->center()).x() + grid.x(), mapFromGlobal(sputtToO2Valve->center()).y() - 0.3*grid.y());
	O2MFC->addLabel("0 sccm; 0 C", setO2FlowDialog);
	O2MFC->setLabelGeometry(0, 0, 0.7*grid.y(), 3*grid.x(), 0.6*grid.y());

	sputtToN2Valve = new VacuumComponent(this, c_ws, ":/images/valve", sputtToN2ValveChangeState);
	sputtToN2Valve->move(sputtToArValve->x(), 4*grid.y());
	sputtToN2Valve->addLabel("N<sub>2</sub>");
	sputtToN2Valve->setLabelGeometry(0, 4*grid.x(), 0, grid.x(), grid.y());

	N2MFC = new VacuumComponent(this, c_ws, 1.8*grid.x(), 0.6*grid.y(), "#00C800", "#4B7C4D", "#4B7C4D", "#505050", "#B0B0B0", setZeroN2FlowDialog, this);
	N2MFC->move(mapFromGlobal(sputtToN2Valve->center()).x() + grid.x(), mapFromGlobal(sputtToN2Valve->center()).y() - 0.3*grid.y());
	N2MFC->addLabel("0 sccm; 0 C", setN2FlowDialog);
	N2MFC->setLabelGeometry(0, 0, 0.7*grid.y(), 3*grid.x(), 0.6*grid.y());

	// Sputtering sources

	for (auto i=0; i<sputtSources.size(); i++) {
		const float spacing = 1.5;
		sputtSources[i] = new VacuumComponent(this, c_ws, ":/images/source", sputtSourceChangeState, new int(i)); // int(i) pointer to be freed at the end of the app
		sputtSources[i]->move(robotToSputtValve->x() + (1.5*i+2)*grid.x(), spacing*grid.y());
		sputtSources[i]->addLabel(QString(c_ws->sputt_sources[i]).replace(QRegularExpression("([0-9]+)"), "<sub>\\1</sub>"), setPowerDialog);
		sputtSources[i]->setLabelGeometry(0, 0, -0.5*grid.y(), 1.5*grid.x(), 0.5*grid.y());
		sputtSources[i]->addLabel("");
		sputtSources[i]->setLabelGeometry(1, 0.5*grid.x(), 0.5*grid.y(), spacing*grid.x(), 0.5*grid.y(), Qt::AlignRight | Qt::AlignVCenter);
		sputtSources[i]->addLabel("");
		sputtSources[i]->setLabelGeometry(2, 0.5*grid.x(), 0.9*grid.y(), spacing*grid.x(), 0.5*grid.y(), Qt::AlignRight | Qt::AlignVCenter);
		sputtSources[i]->addLabel("");
		sputtSources[i]->setLabelGeometry(3, 0.5*grid.x(), 1.3*grid.y(), spacing*grid.x(), 0.5*grid.y(), Qt::AlignRight | Qt::AlignVCenter);
	}

	// Wafer handling

	lift = new VacuumComponent(this, c_ws, 2.5*grid.x(), 3*grid.y(), "#00C800", "#4B7C4D", "#4B7C4D", "#505050", "#B0B0B0", nullptr);
	lift->move(llGauge->pos().x() + 0.5*grid.x(), 1.5*grid.y());
	lift->addLabel("0 mm");
	lift->setLabelGeometry(0, 2.5*grid.x(), 0, 2*grid.x(), 0.6*grid.y());

	robot = new VacuumComponent(this, c_ws, 7*grid.x(), 0.6*grid.y(), "#00C800", "#4B7C4D", "#4B7C4D", "#505050", "#B0B0B0", nullptr);
	robot->move(llToRobotValve->x()+2*grid.x(), 1.5*grid.y());
	robot->addLabel("r = 0 mm");
	robot->setLabelGeometry(0, 0*grid.x(), 1.0*grid.y(), 4*grid.x(), 0.6*grid.y());
	robot->addLabel("𝜃 = 0 deg");
	robot->setLabelGeometry(1, 0*grid.x(), 1.5*grid.y(), 4*grid.x(), 0.6*grid.y());
	robot->addLabel("z = 0 mm");
	robot->setLabelGeometry(2, 0*grid.x(), 2.0*grid.y(), 4*grid.x(), 0.6*grid.y());

	substrateHolder = new VacuumComponent(this, c_ws, 2*grid.x(), 0.6*grid.y(), "#00C800", "#4B7C4D", "#4B7C4D", "#505050", "#B0B0B0", nullptr);
	substrateHolder->move(robotToSputtValve->x() + 3.5*grid.x(), 4*grid.y());
	substrateHolder->addLabel("0 deg");
	substrateHolder->setLabelGeometry(0, 4.0*grid.x(), 0, 4*grid.x(), 0.6*grid.y());
	substrateHolder->addLabel("0 Hz");
	substrateHolder->setLabelGeometry(1, 2.0*grid.x(), 0, 2*grid.x(), 0.6*grid.y());
	substrateHolder->addLabel("0 K");
	substrateHolder->setLabelGeometry(2, -2.0*grid.x(), 0, 2*grid.x(), 0.6*grid.y());

	plasmaSourcesWaterFlowLabel = new QLabel(this);
	plasmaSourcesWaterFlowLabel->setText("0 L/h");
	//plasmaSourcesWaterFlowLabel->setFont(QFont("Helvetica", 10));
	plasmaSourcesWaterFlowLabel->setAlignment(Qt::AlignCenter);
	plasmaSourcesWaterFlowLabel->setGeometry(substrateHolder->x() + 8*grid.x(), substrateHolder->y(), 2*grid.x(), 0.6*grid.y());
}

void SystemViewTab::updateUIPlasmaPower() {
	int res;
	int plasmapower;
	QString reading;
	while (true) {
		std::this_thread::sleep_for(10ms);
		for (auto i=0; i<sputtSources.size(); i++) {
			res = get_power_prclient(c_ws->prclient_ws, i);
			if (res < 0) continue;
			if (res == 0) {
				sputtSources[i]->setLabelText(1, "");
				sputtSources[i]->setLabelText(2, "");
				sputtSources[i]->setLabelText(3, "");
				continue;
			}
			plasmapower = res - 1;
			if (get_type_ppclient(c_ws->ppclient_ws, plasmapower) == mdx) {
				reading = QString::asprintf("%.1f mA", get_float_reading_ppclient(c_ws->ppclient_ws, plasmapower, 0)*1000.);
				sputtSources[i]->setLabelText(1, reading);
				reading = QString::asprintf("%.1f V", get_float_reading_ppclient(c_ws->ppclient_ws, plasmapower, 1));
				sputtSources[i]->setLabelText(2, reading);
			}
			sputtSources[i]->setLabelText(3, QString(get_name_ppclient(c_ws->ppclient_ws, plasmapower)));
		}
	}
}

void SystemViewTab::updateUIShutters() {
	while (true) {
		std::this_thread::sleep_for(20ms);
		uint8_t shutters;
		bool shuttering;
		shutters = get_shutters_shutterclient(c_ws->shutterclient_ws, &shuttering);
		for (auto i=0; i<sputtSources.size(); i++) {
			sputtSources[i]->setState(((shutters >> i) & 1) ? component_states::state_on : component_states::state_off);
		}
	}
}

void SystemViewTab::updateWaferHandling() {
	float r, theta, z, value_f;
	double value_d;
	bool moving;
	while (1) {
		get_position_robot_whclient(c_ws->whclient_ws, &r, &theta, &z, &moving);
		QMetaObject::invokeMethod(robot, "setLabelText", Qt::QueuedConnection, Q_ARG(int, 0), Q_ARG(const QString, QString::asprintf("r = %.2f mm", r)));
		QMetaObject::invokeMethod(robot, "setLabelText", Qt::QueuedConnection, Q_ARG(int, 1), Q_ARG(const QString, QString::asprintf("𝜃 = %.2f deg", theta)));
		QMetaObject::invokeMethod(robot, "setLabelText", Qt::QueuedConnection, Q_ARG(int, 2), Q_ARG(const QString, QString::asprintf("z = %.2f mm", z)));
		get_position_lift_whclient(c_ws->whclient_ws, &value_d);
		QMetaObject::invokeMethod(lift, "setLabelText", Qt::QueuedConnection, Q_ARG(int, 0), Q_ARG(const QString, QString::asprintf("%.2f mm", value_d)));
		get_position_holder_whclient(c_ws->whclient_ws, &value_d);
		QMetaObject::invokeMethod(substrateHolder, "setLabelText", Qt::QueuedConnection, Q_ARG(int, 0), Q_ARG(const QString, QString::asprintf("%.2f deg", value_d)));
		get_velocity_holder_whclient(c_ws->whclient_ws, &value_f);
		QMetaObject::invokeMethod(substrateHolder, "setLabelText", Qt::QueuedConnection, Q_ARG(int, 1), Q_ARG(const QString, QString::asprintf("%.2f Hz", value_f)));
		get_temp_optris(c_ws->optris_ws, &value_f);
		QMetaObject::invokeMethod(substrateHolder, "setLabelText", Qt::QueuedConnection, Q_ARG(int, 2), Q_ARG(const QString, QString::asprintf("%.1f K", value_f)));
		std::this_thread::sleep_for(200ms);
	}
}

void SystemViewTab::updateUIMFC() {
	while (true) {
		std::this_thread::sleep_for(10ms);
		if (c_ws->new_mfc_data <= 0) continue;
		else c_ws->new_mfc_data--;
		N2MFC->setLabelText(0, QString::asprintf("%.1f sccm; %.1f C", c_ws->N2_mfc_flow, c_ws->N2_mfc_temp));
		if (abs(c_ws->N2_mfc_flow_sp)>0.1) N2MFC->setState(component_states::state_on);
		else N2MFC->setState(component_states::state_off);
		ArMFC->setLabelText(0, QString::asprintf("%.1f sccm; %.1f C", c_ws->Ar_mfc_flow, c_ws->Ar_mfc_temp));
		if (abs(c_ws->Ar_mfc_flow_sp)>0.1) ArMFC->setState(component_states::state_on);
		else ArMFC->setState(component_states::state_off);
		O2MFC->setLabelText(0, QString::asprintf("%.1f sccm; %.1f C", c_ws->O2_mfc_flow, c_ws->O2_mfc_temp));
		if (abs(c_ws->O2_mfc_flow_sp)>0.1) O2MFC->setState(component_states::state_on);
		else O2MFC->setState(component_states::state_off);
	}
}

void SystemViewTab::updateUIController() {
	int i;
	float f;
	int e;
	VacuumComponent * cryoPump, * gauge, * cryoGauge, * toCryoValve, * toPrimValve, * cryoToPrimValve, * ventValve, * cryoVentValve;
	struct sputt_workspace * sputt_ws;
	while (true) {
		std::this_thread::sleep_for(10ms);
		if (c_ws->new_controller_data <= 0) continue;
		else c_ws->new_controller_data--;
		for (i=0; i<c_ws->ws->num_chambers; i++) {
			if (strcmp(c_ws->ws->chambers[i]->name, "ll") == 0) {
				cryoPump = llCryoPump;
				gauge = llGauge;
				cryoGauge = llCryoGauge;
				toCryoValve = llToCryoValve;
				toPrimValve = llToPrimValve;
				cryoToPrimValve = llCryoToPrimValve;
				ventValve = llVentValve;
				cryoVentValve = llCryoVentValve;
				llToRobotValve->setState(c_ws->ws->chambers[i]->links[0]->closed_valve);
			} else if (strcmp(c_ws->ws->chambers[i]->name, "robot") == 0) {
				cryoPump = robotCryoPump;
				gauge = robotGauge;
				cryoGauge = robotCryoGauge;
				toCryoValve = robotToCryoValve;
				toPrimValve = robotToPrimValve;
				cryoToPrimValve = robotCryoToPrimValve;
				ventValve = robotVentValve;
				cryoVentValve = robotCryoVentValve;
			} else if (strcmp(c_ws->ws->chambers[i]->name, "sputt") == 0) {
				cryoPump = sputtCryoPump;
				gauge = sputtGauge;
				cryoGauge = sputtCryoGauge;
				toCryoValve = sputtToCryoValve;
				toPrimValve = sputtToPrimValve;
				cryoToPrimValve = sputtCryoToPrimValve;
				ventValve = sputtVentValve;
				cryoVentValve = sputtCryoVentValve;
				robotToSputtValve->setState(c_ws->ws->chambers[i]->links[0]->closed_valve);
				sputt_ws = (struct sputt_workspace *) c_ws->ws->chambers[i]->specific;
				sputtToN2Valve->setState(sputt_ws->N2_v);
				sputtToArValve->setState(sputt_ws->Ar_v);
				sputtToO2Valve->setState(sputt_ws->O2_v);
				f = frexpf10(sputt_ws->vat_p, &e);
				sputtCapGauge->setLabelText(0, QString::asprintf("%.2f × 10<sup>%d</sup> hPa", f, e));
				sputtToCryoValve->setLabelText(0, QString::asprintf("%.0f%%", sputt_ws->vat_aperture));
				f = sputt_ws->water_flow_plasma_sources;
				QMetaObject::invokeMethod(plasmaSourcesWaterFlowLabel, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.0f L/h", f*60)));
				QMetaObject::invokeMethod(plasmaSourcesWaterFlowLabel, "setStyleSheet", Qt::QueuedConnection, Q_ARG(QString, (f < ps_water_flow_min || f > ps_water_flow_max) ? "color:red" : "color:black"));
			} else {
				pdebug("updateUI: invalid chamber name\n");
				break;
			}

			cryoPump->setState(c_ws->ws->chambers[i]->running_cryo ? state_on : state_off);
			cryoPump->setLabelText(0, QString::asprintf("%.0f K", c_ws->ws->chambers[i]->cryo_temp));

			f = frexpf10(c_ws->ws->chambers[i]->cryo_pi_p, &e);
			cryoGauge->setLabelText(0, QString::asprintf("%.2f × 10<sup>%d</sup> hPa", f, e));

			f = frexpf10(c_ws->ws->chambers[i]->fr_p, &e);
			gauge->setLabelText(0, QString::asprintf("%.2f × 10<sup>%d</sup> hPa", f, e));

			toCryoValve->setState(c_ws->ws->chambers[i]->closed_to_cryo_v);
			toPrimValve->setState(c_ws->ws->chambers[i]->closed_to_prim_v);
			cryoToPrimValve->setState(c_ws->ws->chambers[i]->closed_cryo_to_prim_v);
			ventValve->setState(c_ws->ws->chambers[i]->closed_vent_v);
			cryoVentValve->setState(c_ws->ws->chambers[i]->closed_cryo_vent_v);
		}

		systemToPrimPumpValve->setState(c_ws->ws->pumps[0]->closed_inlet_v);

		primPump->setState(c_ws->ws->pumps[0]->running ? state_on : state_off);
		f = (*(float *) &c_ws->ws->pumps[0]->specific)*60;
		primPump->setLabelText(0, QString::asprintf("%.0f L/h", f));
		primPump->setLabelColor(0, (f < 80 || f > 200) ? "red" : "black");

		cryoCompressor->setState(c_ws->ws->pumps[1]->running ? state_on : state_off);
		f = (*(float *) &c_ws->ws->pumps[1]->specific)*60;
		cryoCompressor->setLabelText(0, QString::asprintf("%.0f L/h", f));
		cryoCompressor->setLabelColor(0, (f < 550 || f > 700) ? "red" : "black");

		f = frexpf10(c_ws->ws->pumps[0]->p, &e);
		primGauge->setLabelText(0, QString::asprintf("%.2f × 10<sup>%d</sup> hPa", f, e));
	}
}
