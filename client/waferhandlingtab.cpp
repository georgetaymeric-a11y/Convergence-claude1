#include "waferhandlingtab.h"

#include <thread>
#include <chrono>
using namespace std::chrono_literals;

#include "grid.h"

extern "C" {
#include "client/waferhandlingclient.h"
}

WaferHandlingTab::WaferHandlingTab(struct client_workspace * c_ws, QWidget * parent) :
        QWidget(parent), whclient_ws(c_ws->whclient_ws),
        liftLabel(this),
        initLiftButton(this), homeLiftButton(this), rebootLiftButton(this), resetLiftButton(this),
        zLiftLabel(this), zActualLiftEdit(this),
        z0LiftLabel(this), z0LiftEdit(this),
        dzLiftLabel(this), dzLiftEdit(this),
        slotLiftLabel(this), slotLiftEdit(this), slotMoveLiftButton(this),
        relzLiftLabel(this), relzLiftEdit(this), relMoveLiftButton(this),
        robotLabel(this),
        initRobotButton(this), resetRobotButton(this),
        rRobotLabel(this), rRobotEdit(this), rActualRobotEdit(this), rMoveRobotButton(this),
        thetaRobotLabel(this), thetaRobotEdit(this), thetaActualRobotEdit(this), thetaMoveRobotButton(this),
        zRobotLabel(this), zRobotEdit(this), zActualRobotEdit(this), zMoveRobotButton(this),
        stationDropRobotLabel(this), stationDropRobotEdit(this),
        stationRobotLabel(this), stationRobotEdit(this),
        loadStationRobotButton(this), defineStationRobotButton(this), getStationRobotButton(this), putStationRobotButton(this),
        holderLabel(this),
        initHolderButton(this), homeHolderButton(this), rebootHolderButton(this), resetHolderButton(this), loadingPosHolderButton(this),
        thetaHolderLabel(this), thetaHolderEdit(this), thetaActualHolderEdit(this), thetaMoveHolderButton(this),
        omegaHolderLabel(this), omegaHolderEdit(this), omegaActualHolderEdit(this), omegaMoveHolderButton(this), omegaStopHolderButton(this)
{
	liftLabel.setText("<b>Lift:</b>");
	liftLabel.move(grid.x(), grid.y());
	initLiftButton.move(liftLabel.pos().x(), liftLabel.pos().y() + grid.y());
	initLiftButton.setText("Initialize");
	connect(&initLiftButton, &QPushButton::clicked, this, [this](){init_lift_whclient(whclient_ws);});
	homeLiftButton.move(initLiftButton.pos().x() + 3*grid.x(), initLiftButton.pos().y());
	homeLiftButton.setText("Home");
	connect(&homeLiftButton, &QPushButton::clicked, this, [this](){home_lift_whclient(whclient_ws);});
	rebootLiftButton.move(homeLiftButton.pos().x() + 3*grid.x(), initLiftButton.pos().y());
	rebootLiftButton.setText("Reset");
	connect(&rebootLiftButton, &QPushButton::clicked, this, [this](){reset_lift_whclient(whclient_ws);});
	resetLiftButton.move(rebootLiftButton.pos().x() + 3*grid.x(), initLiftButton.pos().y());
	resetLiftButton.setText("Factory reset");
	connect(&resetLiftButton, &QPushButton::clicked, this, [this](){factory_reset_lift_whclient(whclient_ws);});
	zLiftLabel.setText("z (mm)");
	zLiftLabel.move(liftLabel.pos().x(), initLiftButton.pos().y() + grid.y());
	zActualLiftEdit.setText("nan");
	zActualLiftEdit.move(zLiftLabel.pos().x() + 2*grid.x(), zLiftLabel.pos().y());
	zActualLiftEdit.setFixedWidth(2*grid.x());
	zActualLiftEdit.setEnabled(false);
	z0LiftLabel.setText("z<sub>0</sub> (mm)");
	z0LiftLabel.move(liftLabel.pos().x(), zLiftLabel.pos().y() + grid.y());
	z0LiftEdit.setText(get_string_value_config(c_ws->ws->config, "lift_default_z0"));
	z0LiftEdit.move(z0LiftLabel.pos().x() + 2*grid.x(), z0LiftLabel.pos().y());
	z0LiftEdit.setFixedWidth(2*grid.x());
	z0LiftEdit.setValidator(new QDoubleValidator(&z0LiftEdit));
	dzLiftLabel.setText("∆z (mm)");
	dzLiftLabel.move(z0LiftEdit.pos().x() + 3*grid.x(), z0LiftLabel.pos().y());
	dzLiftEdit.setText(get_string_value_config(c_ws->ws->config, "lift_default_dz"));
	dzLiftEdit.move(dzLiftLabel.pos().x() + 2*grid.x(), dzLiftLabel.pos().y());
	dzLiftEdit.setFixedWidth(2*grid.x());
	dzLiftEdit.setValidator(new QDoubleValidator(&dzLiftEdit));
	slotLiftLabel.setText("slot (1 to 25)");
	slotLiftLabel.move(dzLiftEdit.pos().x() + 3*grid.x(), dzLiftLabel.pos().y());
	slotLiftEdit.setText("1");
	slotLiftEdit.move(slotLiftLabel.pos().x() + 3*grid.x(), slotLiftLabel.pos().y());
	slotLiftEdit.setFixedWidth(2*grid.x());
	slotLiftEdit.setValidator(new QIntValidator(&slotLiftEdit));
	slotMoveLiftButton.move(slotLiftEdit.pos().x() + 3*grid.x(), slotLiftLabel.pos().y());
	slotMoveLiftButton.setText("Move to slot");
	connect(&slotMoveLiftButton, &QPushButton::clicked, this, &WaferHandlingTab::slotMoveLift);
	relzLiftLabel.setText("∆z (mm)");
	relzLiftLabel.move(liftLabel.pos().x(), z0LiftLabel.pos().y() + grid.y());
	relzLiftEdit.setText("0.0");
	relzLiftEdit.move(relzLiftLabel.pos().x() + 2*grid.x(), relzLiftLabel.pos().y());
	relzLiftEdit.setFixedWidth(2*grid.x());
	relzLiftEdit.setValidator(new QDoubleValidator(&relzLiftEdit));
	relMoveLiftButton.move(relzLiftEdit.pos().x() + 3*grid.x(), relzLiftEdit.pos().y());
	relMoveLiftButton.setText("Relative move");
	connect(&relMoveLiftButton, &QPushButton::clicked, this, &WaferHandlingTab::relMoveLift);

	robotLabel.setText("<b>Robot:</b>");
	robotLabel.move(liftLabel.pos().x(), relzLiftLabel.pos().y() + 2*grid.y());
	initRobotButton.move(robotLabel.pos().x(), robotLabel.pos().y() + grid.y());
	initRobotButton.setText("Initialize");
	connect(&initRobotButton, &QPushButton::clicked, this, [this](){init_robot_whclient(whclient_ws);});
	resetRobotButton.move(initRobotButton.pos().x() + 3*grid.x(), initRobotButton.pos().y());
	resetRobotButton.setText("Reset and home");
	connect(&resetRobotButton, &QPushButton::clicked, this, [this](){reset_robot_whclient(whclient_ws);});
	rRobotLabel.setText("r (mm)");
	rRobotLabel.move(initRobotButton.pos().x(), initRobotButton.pos().y() + grid.y());
	rRobotEdit.setText("0");
	rRobotEdit.move(rRobotLabel.pos().x() + 3*grid.x(), rRobotLabel.pos().y());
	rRobotEdit.setFixedWidth(2*grid.x());
	rRobotEdit.setValidator(new QDoubleValidator(&rRobotEdit));
	rActualRobotEdit.setText("nan");
	rActualRobotEdit.move(rRobotEdit.pos().x() + 3*grid.x(), rRobotLabel.pos().y());
	rActualRobotEdit.setFixedWidth(2*grid.x());
	rActualRobotEdit.setEnabled(false);
	rMoveRobotButton.move(rActualRobotEdit.pos().x() + 3*grid.x(), rRobotLabel.pos().y());
	rMoveRobotButton.setText("Move r");
	connect(&rMoveRobotButton, &QPushButton::clicked, this, &WaferHandlingTab::rMoveRobot);
	thetaRobotLabel.setText("𝜃 (deg)");
	thetaRobotLabel.move(rRobotLabel.pos().x(), rRobotLabel.pos().y() + grid.y());
	thetaRobotEdit.setText("0");
	thetaRobotEdit.move(thetaRobotLabel.pos().x() + 3*grid.x(), thetaRobotLabel.pos().y());
	thetaRobotEdit.setFixedWidth(2*grid.x());
	thetaRobotEdit.setValidator(new QDoubleValidator(&thetaRobotEdit));
	thetaActualRobotEdit.setText("nan");
	thetaActualRobotEdit.move(thetaRobotEdit.pos().x() + 3*grid.x(), thetaRobotLabel.pos().y());
	thetaActualRobotEdit.setFixedWidth(2*grid.x());
	thetaActualRobotEdit.setEnabled(false);
	thetaMoveRobotButton.move(thetaActualRobotEdit.pos().x() + 3*grid.x(), thetaRobotLabel.pos().y());
	thetaMoveRobotButton.setText("Move 𝜃");
	connect(&thetaMoveRobotButton, &QPushButton::clicked, this, &WaferHandlingTab::thetaMoveRobot);
	zRobotLabel.setText("z (mm)");
	zRobotLabel.move(rRobotLabel.pos().x(), thetaRobotLabel.pos().y() + grid.y());
	zRobotEdit.setText("0");
	zRobotEdit.move(zRobotLabel.pos().x() + 3*grid.x(), zRobotLabel.pos().y());
	zRobotEdit.setFixedWidth(2*grid.x());
	zRobotEdit.setValidator(new QDoubleValidator(&zRobotEdit));
	zActualRobotEdit.setText("nan");
	zActualRobotEdit.move(zRobotEdit.pos().x() + 3*grid.x(), zRobotLabel.pos().y());
	zActualRobotEdit.setFixedWidth(2*grid.x());
	zActualRobotEdit.setEnabled(false);
	zMoveRobotButton.move(zActualRobotEdit.pos().x() + 3*grid.x(), zRobotLabel.pos().y());
	zMoveRobotButton.setText("Move z");
	connect(&zMoveRobotButton, &QPushButton::clicked, this, &WaferHandlingTab::zMoveRobot);
	stationDropRobotLabel.setText("station drop");
	stationDropRobotLabel.move(rRobotLabel.pos().x(), zRobotLabel.pos().y() + grid.y());
	stationDropRobotEdit.setText("0.1");
	stationDropRobotEdit.move(stationDropRobotLabel.pos().x() + 3*grid.x(), stationDropRobotLabel.pos().y());
	stationDropRobotEdit.setFixedWidth(2*grid.x());
	stationDropRobotEdit.setValidator(new QDoubleValidator(&stationDropRobotEdit));
	stationRobotLabel.setText("station number");
	stationRobotLabel.move(rRobotLabel.pos().x(), stationDropRobotLabel.pos().y() + grid.y());
	stationRobotEdit.setText("1");
	stationRobotEdit.move(stationRobotLabel.pos().x() + 3*grid.x(), stationRobotLabel.pos().y());
	stationRobotEdit.setFixedWidth(grid.x());
	stationRobotEdit.setValidator(new QIntValidator(&stationRobotEdit));
	loadStationRobotButton.move(stationRobotEdit.pos().x() + 3*grid.x(), stationRobotLabel.pos().y());
	loadStationRobotButton.setText("Load station coords");
	loadStationRobotButton.setFixedWidth(4.5*grid.x());
	connect(&loadStationRobotButton, &QPushButton::clicked, this, &WaferHandlingTab::loadStationRobot);
	defineStationRobotButton.move(loadStationRobotButton.pos().x() + 5*grid.x(), stationRobotLabel.pos().y());
	defineStationRobotButton.setText("Set station coords");
	defineStationRobotButton.setFixedWidth(4.5*grid.x());
	connect(&defineStationRobotButton, &QPushButton::clicked, this, &WaferHandlingTab::defineStationRobot);
	getStationRobotButton.move(defineStationRobotButton.pos().x() + 5*grid.x(), stationRobotLabel.pos().y());
	getStationRobotButton.setText("Get object at station");
	getStationRobotButton.setFixedWidth(4.5*grid.x());
	connect(&getStationRobotButton, &QPushButton::clicked, this, &WaferHandlingTab::getStationRobot);
	putStationRobotButton.move(getStationRobotButton.pos().x() + 5*grid.x(), stationRobotLabel.pos().y());
	putStationRobotButton.setText("Put object at station");
	putStationRobotButton.setFixedWidth(4.5*grid.x());
	connect(&putStationRobotButton, &QPushButton::clicked, this, &WaferHandlingTab::putStationRobot);

	holderLabel.setText("<b>Holder:</b>");
	holderLabel.move(liftLabel.pos().x(), stationRobotLabel.pos().y() + 2*grid.y());
	initHolderButton.move(holderLabel.pos().x(), holderLabel.pos().y() + grid.y());
	initHolderButton.setText("Initialize");
	connect(&initHolderButton, &QPushButton::clicked, this, [this](){init_holder_whclient(whclient_ws);});
	homeHolderButton.move(initHolderButton.pos().x() + 3*grid.x(), initHolderButton.pos().y());
	homeHolderButton.setText("Home");
	connect(&homeHolderButton, &QPushButton::clicked, this, [this](){home_holder_whclient(whclient_ws);});
	rebootHolderButton.move(homeHolderButton.pos().x() + 3*grid.x(), initHolderButton.pos().y());
	rebootHolderButton.setText("Reboot");
	connect(&rebootHolderButton, &QPushButton::clicked, this, [this](){reboot_holder_whclient(whclient_ws);});
	resetHolderButton.move(rebootHolderButton.pos().x() + 3*grid.x(), initHolderButton.pos().y());
	resetHolderButton.setText("Factory reset");
	connect(&resetHolderButton, &QPushButton::clicked, this, [this](){reset_holder_whclient(whclient_ws);});
	loadingPosHolderButton.move(resetHolderButton.pos().x() + 3*grid.x(), initHolderButton.pos().y());
	loadingPosHolderButton.setText("Go to loading position");
	connect(&loadingPosHolderButton, &QPushButton::clicked, this, [this](){loading_position_holder_whclient(whclient_ws);});
	thetaHolderLabel.setText("𝜃 (deg)");
	thetaHolderLabel.move(holderLabel.pos().x(), initHolderButton.pos().y() + grid.y());
	thetaHolderEdit.setText(get_string_value_config(c_ws->ws->config, "holder_loading_theta"));
	thetaHolderEdit.move(thetaHolderLabel.pos().x() + 3*grid.x(), thetaHolderLabel.pos().y());
	thetaHolderEdit.setFixedWidth(2*grid.x());
	thetaHolderEdit.setValidator(new QDoubleValidator(&thetaHolderEdit));
	thetaActualHolderEdit.setText("nan");
	thetaActualHolderEdit.move(thetaHolderEdit.pos().x() + 3*grid.x(), thetaHolderLabel.pos().y());
	thetaActualHolderEdit.setFixedWidth(2*grid.x());
	thetaActualHolderEdit.setEnabled(false);
	thetaMoveHolderButton.move(thetaActualHolderEdit.pos().x() + 3*grid.x(), thetaHolderLabel.pos().y());
	thetaMoveHolderButton.setText("Move 𝜃");
	connect(&thetaMoveHolderButton, &QPushButton::clicked, this, &WaferHandlingTab::thetaMoveHolder);
	omegaHolderLabel.setText("𝜔 (Hz)");
	omegaHolderLabel.move(holderLabel.pos().x(), thetaHolderLabel.pos().y() + grid.y());
	omegaHolderEdit.setText("0");
	omegaHolderEdit.move(omegaHolderLabel.pos().x() + 3*grid.x(), omegaHolderLabel.pos().y());
	omegaHolderEdit.setFixedWidth(2*grid.x());
	omegaHolderEdit.setValidator(new QDoubleValidator(&omegaHolderEdit));
	omegaActualHolderEdit.setText("nan");
	omegaActualHolderEdit.move(omegaHolderEdit.pos().x() + 3*grid.x(), omegaHolderLabel.pos().y());
	omegaActualHolderEdit.setFixedWidth(2*grid.x());
	omegaActualHolderEdit.setEnabled(false);
	omegaMoveHolderButton.move(omegaActualHolderEdit.pos().x() + 3*grid.x(), omegaHolderLabel.pos().y());
	omegaMoveHolderButton.setText("Rotate");
	connect(&omegaMoveHolderButton, &QPushButton::clicked, this, &WaferHandlingTab::omegaMoveHolder);
	omegaStopHolderButton.move(omegaMoveHolderButton.pos().x() + 3*grid.x(), omegaHolderLabel.pos().y());
	omegaStopHolderButton.setText("Stop rotation");
	connect(&omegaStopHolderButton, &QPushButton::clicked, this, [this](){stop_omega_holder_whclient(whclient_ws, false);});

	std::thread updateReadingsThread(&WaferHandlingTab::updateReadings, this);
	updateReadingsThread.detach();

}

int WaferHandlingTab::slotMoveLift() {
	int slot = slotLiftEdit.text().toInt();
	if (slot > 25 || slot < 1) {
		pdebug("slotMoveLift: invalid slot\n");
		return -1;
	}
	return goto_lift_whclient(whclient_ws, -(z0LiftEdit.text().toFloat() + dzLiftEdit.text().toFloat()*(slotLiftEdit.text().toInt()-1)));
}

int WaferHandlingTab::relMoveLift() {
	return move_lift_whclient(whclient_ws, relzLiftEdit.text().toFloat());
}

int WaferHandlingTab::rMoveRobot() {
	return move_r_robot_whclient(whclient_ws, rRobotEdit.text().toFloat());
}

int WaferHandlingTab::thetaMoveRobot() {
	return move_theta_robot_whclient(whclient_ws, thetaRobotEdit.text().toFloat());
}

int WaferHandlingTab::zMoveRobot() {
	return move_z_robot_whclient(whclient_ws, zRobotEdit.text().toFloat());
}

int WaferHandlingTab::loadStationRobot() {
	float rPos, thetaPos, zPos, drop;
	int station = stationRobotEdit.text().toInt();
	load_station_robot_whclient(whclient_ws, station, &rPos, &thetaPos, &zPos, &drop);
	rRobotEdit.setText(QString::asprintf("%.2f", rPos));
	thetaRobotEdit.setText(QString::asprintf("%.2f", thetaPos));
	zRobotEdit.setText(QString::asprintf("%.2f", zPos));
	stationDropRobotEdit.setText(QString::asprintf("%.2f", drop));
	return 0;
}

int WaferHandlingTab::defineStationRobot() {
	float rPos = rRobotEdit.text().toFloat();
	float thetaPos = thetaRobotEdit.text().toFloat();
	float zPos = zRobotEdit.text().toFloat();
	int station = stationRobotEdit.text().toInt();
	float drop = stationDropRobotEdit.text().toFloat();
	return define_station_robot_whclient(whclient_ws, station, rPos, thetaPos, zPos, drop);
}

int WaferHandlingTab::putStationRobot() {
	return put_station_robot_whclient(whclient_ws, stationRobotEdit.text().toInt());
}

int WaferHandlingTab::getStationRobot() {
	return get_station_robot_whclient(whclient_ws, stationRobotEdit.text().toInt());
}

void WaferHandlingTab::updateReadings() {
	float r, theta, z, value_f;
	double value_d;
	bool moving;
	while (1) {
		get_position_robot_whclient(whclient_ws, &r, &theta, &z, &moving);
		QMetaObject::invokeMethod(&rActualRobotEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", r)));
		QMetaObject::invokeMethod(&thetaActualRobotEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", theta)));
		QMetaObject::invokeMethod(&zActualRobotEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", z)));
		get_position_lift_whclient(whclient_ws, &value_d);
		QMetaObject::invokeMethod(&zActualLiftEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", value_d)));
		get_position_holder_whclient(whclient_ws, &value_d);
		QMetaObject::invokeMethod(&thetaActualHolderEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", value_d)));
		get_velocity_holder_whclient(whclient_ws, &value_f);
		QMetaObject::invokeMethod(&omegaActualHolderEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", value_f)));
		std::this_thread::sleep_for(200ms);
	}
}

int WaferHandlingTab::thetaMoveHolder() {
	return move_theta_holder_whclient(whclient_ws, thetaHolderEdit.text().toFloat());
}

int WaferHandlingTab::omegaMoveHolder() {
	return move_omega_holder_whclient(whclient_ws, omegaHolderEdit.text().toFloat());
}
