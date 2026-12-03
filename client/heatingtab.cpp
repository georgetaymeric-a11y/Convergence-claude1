#include "heatingtab.h"

#include <thread>

#include "grid.h"

#include <QDoubleValidator>

HeatingTab::HeatingTab(struct client_workspace * c_ws, QWidget *parent):
        QWidget{parent}, optris_ws(c_ws->optris_ws), heat_ps_ws(c_ws->heat_ps_ws), pid_ws(c_ws->pid_ws),
        pyroLabel(this),
        tempLabel(this), tempActualEdit(this),
        heatPSLabel(this),
        voltageSPLabel(this), voltageSPEdit(this), voltageSPActualEdit(this), voltageActualEdit(this), setVoltageSPButton(this),
        currentSPLabel(this), currentSPEdit(this), currentSPActualEdit(this), currentActualEdit(this), setCurrentSPButton(this),
        powerLabel(this), powerActualEdit(this),
        voltagePLabel(this), voltagePEdit(this), voltagePActualEdit(this), setVoltagePButton(this),
        stateLabel(this), stateActualEdit(this), turnOnButton(this), turnOffButton(this),
        PIDLabel(this),
        targetTempLabel(this), targetTempEdit(this), targetTempActualEdit(this), setTargetTempButton(this),
        rampLabel(this), rampEdit(this), rampActualEdit(this), setRampButton(this),
        maxOutputRampLabel(this), maxOutputRampEdit(this), maxOutputRampActualEdit(this), setMaxOutputRampButton(this),
        maxRampDeltaLabel(this), maxRampDeltaEdit(this), maxRampDeltaActualEdit(this), setMaxRampDeltaButton(this),
        pLabel(this), pEdit(this), pActualEdit(this), setPButton(this),
        iLabel(this), iEdit(this), iActualEdit(this), setIButton(this),
        dLabel(this), dEdit(this), dActualEdit(this), setDButton(this)
{
	pyroLabel.setText("<b>Pyrometer:</b>");
	pyroLabel.move(grid.x(), grid.y());
	tempLabel.setText("T (K)");
	tempLabel.move(pyroLabel.pos().x(), pyroLabel.pos().y() + grid.y());
	tempActualEdit.setText("nan");
	tempActualEdit.move(tempLabel.pos().x() + 2*grid.x(), tempLabel.pos().y());
	tempActualEdit.setFixedWidth(2*grid.x());
	tempActualEdit.setEnabled(false);

	heatPSLabel.setText("<b>Power supply:</b>");
	heatPSLabel.move(pyroLabel.pos().x(), tempActualEdit.pos().y() + 2*grid.y());

	voltageSPLabel.setText("Voltage (V)");
	voltageSPLabel.move(heatPSLabel.pos().x(), heatPSLabel.pos().y() + grid.y());
	voltageSPEdit.setText("0");
	voltageSPEdit.move(voltageSPLabel.pos().x() + 3*grid.x(), voltageSPLabel.pos().y());
	voltageSPEdit.setFixedWidth(2*grid.x());
	voltageSPEdit.setValidator(new QDoubleValidator(&voltageSPEdit));
	voltageSPActualEdit.setText("nan");
	voltageSPActualEdit.move(voltageSPEdit.pos().x() + 3*grid.x(), voltageSPLabel.pos().y());
	voltageSPActualEdit.setFixedWidth(2*grid.x());
	voltageSPActualEdit.setEnabled(false);
	voltageActualEdit.setText("nan");
	voltageActualEdit.move(voltageSPActualEdit.pos().x() + 3*grid.x(), voltageSPLabel.pos().y());
	voltageActualEdit.setFixedWidth(2*grid.x());
	voltageActualEdit.setEnabled(false);
	setVoltageSPButton.move(voltageActualEdit.pos().x() + 3*grid.x(), voltageSPLabel.pos().y());
	setVoltageSPButton.setText("Set voltage");
	connect(&setVoltageSPButton, &QPushButton::clicked, this, &HeatingTab::setVoltage);

	currentSPLabel.setText("Current (A)");
	currentSPLabel.move(heatPSLabel.pos().x(), voltageSPLabel.pos().y() + grid.y());
	currentSPEdit.setText("0");
	currentSPEdit.move(currentSPLabel.pos().x() + 3*grid.x(), currentSPLabel.pos().y());
	currentSPEdit.setFixedWidth(2*grid.x());
	currentSPEdit.setValidator(new QDoubleValidator(&currentSPEdit));
	currentSPActualEdit.setText("nan");
	currentSPActualEdit.move(currentSPEdit.pos().x() + 3*grid.x(), currentSPLabel.pos().y());
	currentSPActualEdit.setFixedWidth(2*grid.x());
	currentSPActualEdit.setEnabled(false);
	currentActualEdit.setText("nan");
	currentActualEdit.move(currentSPActualEdit.pos().x() + 3*grid.x(), currentSPLabel.pos().y());
	currentActualEdit.setFixedWidth(2*grid.x());
	currentActualEdit.setEnabled(false);
	setCurrentSPButton.move(currentActualEdit.pos().x() + 3*grid.x(), currentSPLabel.pos().y());
	setCurrentSPButton.setText("Set current");
	connect(&setCurrentSPButton, &QPushButton::clicked, this, &HeatingTab::setCurrent);

	powerLabel.setText("Power (W)");
	powerLabel.move(heatPSLabel.pos().x(), currentSPLabel.pos().y() + grid.y());
	powerActualEdit.setText("nan");
	powerActualEdit.move(powerLabel.pos().x() + 6*grid.x(), powerLabel.pos().y());
	powerActualEdit.setFixedWidth(2*grid.x());
	powerActualEdit.setEnabled(false);

	voltagePLabel.setText("OVP (V)");
	voltagePLabel.move(heatPSLabel.pos().x(), powerLabel.pos().y() + grid.y());
	voltagePEdit.setText(get_string_value_config(c_ws->ws->config, "heat_ps_ovp"));
	voltagePEdit.move(voltagePLabel.pos().x() + 3*grid.x(), voltagePLabel.pos().y());
	voltagePEdit.setFixedWidth(2*grid.x());
	voltagePEdit.setValidator(new QDoubleValidator(&voltagePEdit));
	voltagePActualEdit.setText("nan");
	voltagePActualEdit.move(voltagePEdit.pos().x() + 3*grid.x(), voltagePLabel.pos().y());
	voltagePActualEdit.setFixedWidth(2*grid.x());
	voltagePActualEdit.setEnabled(false);
	setVoltagePButton.move(voltagePActualEdit.pos().x() + 3*grid.x(), voltagePLabel.pos().y());
	setVoltagePButton.setText("Set voltage limit");
	connect(&setVoltagePButton, &QPushButton::clicked, this, &HeatingTab::setVoltageP);

	stateLabel.setText("State");
	stateLabel.move(heatPSLabel.pos().x(), voltagePLabel.pos().y() + grid.y());
	stateActualEdit.setText("nan");
	stateActualEdit.move(stateLabel.pos().x() + 6*grid.x(), stateLabel.pos().y());
	stateActualEdit.setFixedWidth(2*grid.x());
	stateActualEdit.setEnabled(false);
	turnOnButton.move(heatPSLabel.pos().x(), stateLabel.pos().y() + grid.y());
	turnOnButton.setText("Turn ON");
	connect(&turnOnButton, &QPushButton::clicked, this, &HeatingTab::turnOn);
	turnOffButton.move(turnOnButton.pos().x() + 3*grid.y(), turnOnButton.pos().y());
	turnOffButton.setText("Turn OFF");
	connect(&turnOffButton, &QPushButton::clicked, this, &HeatingTab::turnOff);

	PIDLabel.setText("<b>PID:</b>");
	PIDLabel.move(heatPSLabel.pos().x(), turnOnButton.pos().y() + 2*grid.y());
	targetTempLabel.setText("Target T (K)");
	targetTempLabel.move(PIDLabel.pos().x(), PIDLabel.pos().y() + grid.y());
	targetTempEdit.setText("0");
	targetTempEdit.move(targetTempLabel.pos().x() + 3*grid.x(), targetTempLabel.pos().y());
	targetTempEdit.setFixedWidth(2*grid.x());
	targetTempEdit.setValidator(new QDoubleValidator(&targetTempEdit));
	targetTempActualEdit.setText("nan");
	targetTempActualEdit.move(targetTempEdit.pos().x() + 3*grid.x(), targetTempLabel.pos().y());
	targetTempActualEdit.setFixedWidth(2*grid.x());
	targetTempActualEdit.setEnabled(false);
	setTargetTempButton.move(targetTempActualEdit.pos().x() + 3*grid.x(), targetTempLabel.pos().y());
	setTargetTempButton.setText("Set target temperature");
	connect(&setTargetTempButton, &QPushButton::clicked, this, &HeatingTab::setTargetTemp);

	rampLabel.setText("Temp. ramp (K/s)");
	rampLabel.move(PIDLabel.pos().x(), targetTempLabel.pos().y() + grid.y());
	rampEdit.setText(get_string_value_config(c_ws->ws->config, "pid_ramp"));
	rampEdit.move(rampLabel.pos().x() + 3*grid.x(), rampLabel.pos().y());
	rampEdit.setFixedWidth(2*grid.x());
	rampEdit.setValidator(new QDoubleValidator(&rampEdit));
	rampActualEdit.setText("nan");
	rampActualEdit.move(rampEdit.pos().x() + 3*grid.x(), rampLabel.pos().y());
	rampActualEdit.setFixedWidth(2*grid.x());
	rampActualEdit.setEnabled(false);
	setRampButton.move(rampActualEdit.pos().x() + 3*grid.x(), rampLabel.pos().y());
	setRampButton.setText("Set temperature ramp");
	connect(&setRampButton, &QPushButton::clicked, this, &HeatingTab::setRamp);

	maxOutputRampLabel.setText("Max output ramp (V/s)");
	maxOutputRampLabel.move(PIDLabel.pos().x(), rampLabel.pos().y() + grid.y());
	maxOutputRampEdit.setText(get_string_value_config(c_ws->ws->config, "pid_max_output_ramp"));
	maxOutputRampEdit.move(maxOutputRampLabel.pos().x() + 3*grid.x(), maxOutputRampLabel.pos().y());
	maxOutputRampEdit.setFixedWidth(2*grid.x());
	maxOutputRampEdit.setValidator(new QDoubleValidator(&maxOutputRampEdit));
	maxOutputRampActualEdit.setText("nan");
	maxOutputRampActualEdit.move(maxOutputRampEdit.pos().x() + 3*grid.x(), maxOutputRampLabel.pos().y());
	maxOutputRampActualEdit.setFixedWidth(2*grid.x());
	maxOutputRampActualEdit.setEnabled(false);
	setMaxOutputRampButton.move(maxOutputRampActualEdit.pos().x() + 3*grid.x(), maxOutputRampLabel.pos().y());
	setMaxOutputRampButton.setText("Set max output ramp");
	connect(&setMaxOutputRampButton, &QPushButton::clicked, this, &HeatingTab::setMaxOutputRamp);

	maxRampDeltaLabel.setText("Max ramp delta (K)");
	maxRampDeltaLabel.move(PIDLabel.pos().x(), maxOutputRampLabel.pos().y() + grid.y());
	maxRampDeltaEdit.setText(get_string_value_config(c_ws->ws->config, "pid_max_ramp_delta"));
	maxRampDeltaEdit.move(maxRampDeltaLabel.pos().x() + 3*grid.x(), maxRampDeltaLabel.pos().y());
	maxRampDeltaEdit.setFixedWidth(2*grid.x());
	maxRampDeltaEdit.setValidator(new QDoubleValidator(&maxRampDeltaEdit));
	maxRampDeltaActualEdit.setText("nan");
	maxRampDeltaActualEdit.move(maxRampDeltaEdit.pos().x() + 3*grid.x(), maxRampDeltaLabel.pos().y());
	maxRampDeltaActualEdit.setFixedWidth(2*grid.x());
	maxRampDeltaActualEdit.setEnabled(false);
	setMaxRampDeltaButton.move(maxRampDeltaActualEdit.pos().x() + 3*grid.x(), maxRampDeltaLabel.pos().y());
	setMaxRampDeltaButton.setText("Set max ramp delta");
	connect(&setMaxRampDeltaButton, &QPushButton::clicked, this, &HeatingTab::setMaxRampDelta);

	pLabel.setText("P");
	pLabel.move(PIDLabel.pos().x(), maxRampDeltaLabel.pos().y() + grid.y());
	pEdit.setText(get_string_value_config(c_ws->ws->config, "pid_p"));
	pEdit.move(pLabel.pos().x() + 3*grid.x(), pLabel.pos().y());
	pEdit.setFixedWidth(2*grid.x());
	pEdit.setValidator(new QDoubleValidator(&pEdit));
	pActualEdit.setText("nan");
	pActualEdit.move(pEdit.pos().x() + 3*grid.x(), pLabel.pos().y());
	pActualEdit.setFixedWidth(2*grid.x());
	pActualEdit.setEnabled(false);
	setPButton.move(pActualEdit.pos().x() + 3*grid.x(), pLabel.pos().y());
	setPButton.setText("Set P parameter");
	connect(&setPButton, &QPushButton::clicked, this, &HeatingTab::setP);

	iLabel.setText("I");
	iLabel.move(PIDLabel.pos().x(), pLabel.pos().y() + grid.y());
	iEdit.setText(get_string_value_config(c_ws->ws->config, "pid_i"));
	iEdit.move(iLabel.pos().x() + 3*grid.x(), iLabel.pos().y());
	iEdit.setFixedWidth(2*grid.x());
	iEdit.setValidator(new QDoubleValidator(&iEdit));
	iActualEdit.setText("nan");
	iActualEdit.move(iEdit.pos().x() + 3*grid.x(), iLabel.pos().y());
	iActualEdit.setFixedWidth(2*grid.x());
	iActualEdit.setEnabled(false);
	setIButton.move(iActualEdit.pos().x() + 3*grid.x(), iLabel.pos().y());
	setIButton.setText("Set I parameter");
	connect(&setIButton, &QPushButton::clicked, this, &HeatingTab::setI);

	dLabel.setText("D");
	dLabel.move(PIDLabel.pos().x(), iLabel.pos().y() + grid.y());
	dEdit.setText(get_string_value_config(c_ws->ws->config, "pid_d"));
	dEdit.move(dLabel.pos().x() + 3*grid.x(), dLabel.pos().y());
	dEdit.setFixedWidth(2*grid.x());
	dEdit.setValidator(new QDoubleValidator(&dEdit));
	dActualEdit.setText("nan");
	dActualEdit.move(dEdit.pos().x() + 3*grid.x(), dLabel.pos().y());
	dActualEdit.setFixedWidth(2*grid.x());
	dActualEdit.setEnabled(false);
	setDButton.move(dActualEdit.pos().x() + 3*grid.x(), dLabel.pos().y());
	setDButton.setText("Set D parameter");
	connect(&setDButton, &QPushButton::clicked, this, &HeatingTab::setD);

	std::thread updateReadingsThread(&HeatingTab::updateReadings, this);
	updateReadingsThread.detach();
}

void HeatingTab::updateReadings() {
	float value_f, voltage, current;
	bool value_b;
	while (1) {
		get_temp_optris(optris_ws, &value_f);
		QMetaObject::invokeMethod(&tempActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", value_f)));

		get_voltage_sp_heat_ps(heat_ps_ws, &value_f);
		QMetaObject::invokeMethod(&voltageSPActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", value_f)));
		get_voltage_heat_ps(heat_ps_ws, &voltage);
		QMetaObject::invokeMethod(&voltageActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", voltage)));

		get_current_sp_heat_ps(heat_ps_ws, &value_f);
		QMetaObject::invokeMethod(&currentSPActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", value_f)));
		get_current_heat_ps(heat_ps_ws, &current);
		QMetaObject::invokeMethod(&currentActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", current)));

		QMetaObject::invokeMethod(&powerActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", voltage*current)));

		get_voltage_protection_heat_ps(heat_ps_ws, &value_f);
		QMetaObject::invokeMethod(&voltagePActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", value_f)));

		get_state_heat_ps(heat_ps_ws, &value_b);
		QMetaObject::invokeMethod(&stateActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, value_b ? "ON" : "OFF"));

		get_target_pid(pid_ws, &value_f);
		QMetaObject::invokeMethod(&targetTempActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", value_f)));
		get_ramp_pid(pid_ws, &value_f);
		QMetaObject::invokeMethod(&rampActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", value_f)));
		get_max_output_ramp_pid(pid_ws, &value_f);
		QMetaObject::invokeMethod(&maxOutputRampActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", value_f)));
		get_max_ramp_delta_pid(pid_ws, &value_f);
		QMetaObject::invokeMethod(&maxRampDeltaActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.1f", value_f)));

		float p, i, d;
		get_pid(pid_ws, &p, &i, &d);
		QMetaObject::invokeMethod(&pActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", p)));
		QMetaObject::invokeMethod(&iActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", i)));
		QMetaObject::invokeMethod(&dActualEdit, "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", d)));
	}
}

int HeatingTab::setVoltage() {
	return set_voltage_heat_ps(heat_ps_ws, voltageSPEdit.text().toFloat());
}

int HeatingTab::setVoltageP() {
	return set_voltage_protection_heat_ps(heat_ps_ws, voltagePEdit.text().toFloat());
}

int HeatingTab::setCurrent() {
	return set_current_heat_ps(heat_ps_ws, currentSPEdit.text().toFloat());
}

int HeatingTab::turnOn() {
	return set_on_heat_ps(heat_ps_ws);
}

int HeatingTab::turnOff() {
	return set_off_heat_ps(heat_ps_ws);
}

void HeatingTab::setTargetTemp() {
	set_target_pid(pid_ws, targetTempEdit.text().toFloat());
}

void HeatingTab::setRamp() {
	set_ramp_pid(pid_ws, rampEdit.text().toFloat());
}

void HeatingTab::setMaxOutputRamp() {
	set_max_output_ramp_pid(pid_ws, maxOutputRampEdit.text().toFloat());
}

void HeatingTab::setMaxRampDelta() {
	set_max_ramp_delta_pid(pid_ws, maxRampDeltaEdit.text().toFloat());
}

void HeatingTab::setP() {
	float p, i, d;
	get_pid(pid_ws, &p, &i, &d);
	set_pid(pid_ws, pEdit.text().toFloat(), i, d);
}

void HeatingTab::setI() {
	float p, i, d;
	get_pid(pid_ws, &p, &i, &d);
	set_pid(pid_ws, p, iEdit.text().toFloat(), d);
}

void HeatingTab::setD() {
	float p, i, d;
	get_pid(pid_ws, &p, &i, &d);
	set_pid(pid_ws, p, i, dEdit.text().toFloat());
}
