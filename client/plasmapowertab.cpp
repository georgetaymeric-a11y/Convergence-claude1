#include "plasmapowertab.h"

#include <thread>
#include <chrono>
using namespace std::chrono_literals;

#include <QDebug>
#include <QMessageBox>

#include "grid.h"

extern "C" {
#include "specific/specific_chambers.h"
#include "common/mdx.h"
}

PlasmaPower::PlasmaPower(QWidget * parent, struct ppclient_workspace * ppclient_ws, int i, int x, int y, QStringList & regList, QStringList & readingsList) :
        QWidget(parent),
        ppclient_ws(ppclient_ws),
        pp_i(i),
        name("<b>" + QString(get_name_ppclient(ppclient_ws, i)) + "</b>", parent),
        regComboBox(parent),
        valueRegEdit(parent),
        valueRegButton("Set setpoint", parent),
        powerOnButton("Turn On", parent),
        powerOffButton("Turn Off", parent)
{
	QLabel * magLabel;
	QLineEdit * magValue;
	int lastY;
	name.move(x, y);
	regComboBox.addItems(regList);
	regComboBox.move(name.x(), name.y() + grid.y());
	changeReg();
	connect(&regComboBox, &QComboBox::textActivated, this, &PlasmaPower::changeReg);
	valueRegEdit.setFixedWidth(2*grid.x());
	valueRegEdit.setValidator(new QDoubleValidator(&valueRegEdit));
	valueRegEdit.move(regComboBox.x() + 3*grid.x(), regComboBox.y());
	valueRegButton.move(valueRegEdit.x() + 3*grid.x(), regComboBox.y());
	connect(&valueRegButton, &QPushButton::clicked, this, &PlasmaPower::changeValueReg);
	lastY = valueRegEdit.y();
	for (const auto & mag : readingsList) {
		lastY += grid.y();
		magLabel = new QLabel(mag, parent);
		magLabel->move(regComboBox.x(), lastY);
		magValue = new QLineEdit(parent);
		magValue->move(valueRegEdit.x(), lastY);
		magValue->setFixedWidth(2*grid.x());
		magValue->setEnabled(false);
		readingsValues.push_back(std::make_tuple(magLabel, magValue));
	}
	powerOnButton.move(regComboBox.x(), lastY + grid.y());
	connect(&powerOnButton, &QPushButton::clicked, this, &PlasmaPower::power_on);
	powerOffButton.move(powerOnButton.x() + 2*grid.x(), powerOnButton.y());
	connect(&powerOffButton, &QPushButton::clicked, this, &PlasmaPower::power_off);
}

void PlasmaPower::changeReg() {
	set_reg_ppclient(ppclient_ws, pp_i, regComboBox.currentIndex());
}

void PlasmaPower::changeValueReg() {
	if (get_type_ppclient(ppclient_ws, pp_i) == mdx && regComboBox.currentIndex() == 0) {
		set_value_reg_ppclient(ppclient_ws, pp_i, regComboBox.currentIndex(), valueRegEdit.text().toFloat()/1000); // current in mA
	}
	else set_value_reg_ppclient(ppclient_ws, pp_i, regComboBox.currentIndex(), valueRegEdit.text().toFloat());
}

void PlasmaPower::power_on() {
	int res;
	res = power_on_ppclient(ppclient_ws, pp_i);
	if (res == -2) QMessageBox::critical(this->parentWidget(), "Error", "Invalid water flow. Plasma power supply not turned on");
}

void PlasmaPower::power_off() {
	power_off_ppclient(ppclient_ws, pp_i);
}

/*const QString PlasmaPower::getName() {
	return name.text();
}*/

void PlasmaPower::updateReadings() {
	float value;
	for (size_t i=0; i<readingsValues.size(); i++) {
		value = get_float_reading_ppclient(ppclient_ws, pp_i, i);
		if ((get_type_ppclient(ppclient_ws, pp_i) == mdx && i == 0) ||
		    (get_type_ppclient(ppclient_ws, pp_i) == mdx && i == 3 && regComboBox.currentIndex() == 0)) value *= 1000; // current in mA
		// use invokeMethod because this will run in a custom thread
		QMetaObject::invokeMethod(std::get<1>(readingsValues[i]), "setText", Qt::QueuedConnection, Q_ARG(QString, QString::asprintf("%.2f", value)));
	}
}

PlasmaPowerTab::PlasmaPowerTab(struct client_workspace * c_ws, QWidget * parent) :
        QWidget(parent), ppclient_ws(c_ws->ppclient_ws),
        openWaterValveButton(this), closeWaterValveButton(this)
{
	openWaterValveButton.setText("Open water valve");
	openWaterValveButton.move(grid.x(), grid.y());
	connect(&openWaterValveButton, &QPushButton::clicked, this, [this](){open_water_ppclient(ppclient_ws);});
	closeWaterValveButton.setText("Close water valve");
	closeWaterValveButton.move(openWaterValveButton.x() + 3.5*grid.x(), openWaterValveButton.y());
	connect(&closeWaterValveButton, &QPushButton::clicked, this, [this](){close_water_ppclient(ppclient_ws);});
	QStringList regList;
	QStringList readingsList;
	enum pp_type pp_type;
	for (auto i=0; i<get_nb_ppclient(ppclient_ws); i++) {
		regList.clear();
		readingsList.clear();
		pp_type = get_type_ppclient(ppclient_ws, i);
		if (pp_type==mdx || pp_type==pdc) {
			regList.append("Current (mA)");
			regList.append("Voltage (V)");
			regList.append("Power (W)");
			readingsList.append("Current (mA)");
			readingsList.append("Voltage (V)");
			readingsList.append("Power (W)");
			readingsList.append("Setpoint (mA/V/W)");
		} else if (pp_type==rfpp) {
			regList.append("Power (W)");
			readingsList.append("F. power (W)");
			readingsList.append("R. power (W)");
			readingsList.append("Setpoint (W)");
		}
		ppList.push_back(new PlasmaPower(this, ppclient_ws, i, grid.x() + 9*grid.x()*(i/2), (3+(4+regList.length())*(i%2))*grid.y(), regList, readingsList));
	}
	std::thread updateReadingsThread(&PlasmaPowerTab::updateReadings, this);
	updateReadingsThread.detach();
}

PlasmaPowerTab::~PlasmaPowerTab() {
	for (const auto& p: ppList) {
		delete p;
	}
}

void PlasmaPowerTab::updateReadings() {
	while (true) {
		for (const auto pp : ppList) pp->updateReadings();
		std::this_thread::sleep_for(200ms);
	}
}
