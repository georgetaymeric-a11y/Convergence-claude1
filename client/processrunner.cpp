#include "processrunner.h"
#include "common/processitemview.h"

#include <thread>
#include <deque>

#include <QDebug>

extern "C" {
#include "common/states.h"
}

ProcessRunner::ProcessRunner(struct client_workspace * c_ws, QListWidget * output) :
        c_ws(c_ws), processes(nullptr), runRequest(false), awaitValidation(false), running(false), logger(c_ws), output(output)
{
	std::thread processRunnerThread(&ProcessRunner::thread, this, output);
	processRunnerThread.detach();
}

void ProcessRunner::thread(QListWidget * output) {
	Process * process;
	int slot;
	QString processFileName;
	QString processName;
	while (true) {
		running = runRequest;
		if (!running) logger.stop();
		// while not runRequest, wait
		{
			std::unique_lock<std::mutex> lock(runRequestMutex);
			runRequestCV.wait(lock, [&]{ return runRequest; });
		}
		running = runRequest;
		if (running) {
			const std::lock_guard<std::mutex> lock(processesMutex);
			for (auto slotAndProcess : * processes) {
				running = runRequest;
				if (!running) break;
				slot = std::get<0>(slotAndProcess);
				processName = std::get<1>(slotAndProcess);
				processFileName = std::get<2>(slotAndProcess);
				process = std::get<3>(slotAndProcess);
				if (process == nullptr) continue;
				logger.start(slot, processFileName, process, processName);
				size_t item_i;
				try {
					// loop through the process and check all items
					for (item_i=0; item_i<process->items.size(); item_i++) {
						auto item = process->items[item_i];
						int go_next_item_i;
						treatProcessItem(false, slot, item_i, item, go_next_item_i);
					}
					// treat all process items
					loops.clear();
					for (item_i=0; item_i<process->items.size(); item_i++) {
						auto item = process->items[item_i];
						running = runRequest;
						if (!running) break;
						output->addItem(QString("process %1: line %2: %3").arg(processName).arg(item_i+1).arg(ProcessItemView::getItemString(item)));
						int go_next_item_i;
						treatProcessItem(true, slot, item_i, item, go_next_item_i);
						if (go_next_item_i >= 0) item_i = go_next_item_i - 1; // -1 because for loop ++
					}
				} catch (const QString & message) {
					output->addItem(QString("process %1, line %2: ").arg(processName).arg(item_i+1) + message);
					auto item = output->item(output->count() - 1);
					item->setForeground(red);
					runRequest = false;
					break;
				}
				logger.stop();
				stopProcess(std::vector<int>{});
				if (runRequest) {
					output->addItem(QString("process %1: finished successfully").arg(processName));
					output->item(output->count() - 1)->setForeground(green);
				} else {
					output->addItem(QString("process %1: finished at request").arg(processName));
					output->item(output->count() - 1)->setForeground(QColor(255, 128, 0));
				}
			}
			runRequest = false;
		}
	}
}

void ProcessRunner::setProcesses(std::vector<std::tuple<int, QString, QString, Process *>> * newProcesses) {
	if (running) {
		delete newProcesses;
		return;
	}
	const std::lock_guard<std::mutex> lock(processesMutex);
	if (processes != nullptr) delete processes;
	processes = newProcesses;
}

void ProcessRunner::turn(bool state) {
	std::unique_lock<std::mutex> lock(runRequestMutex);
	runRequest = state;
	lock.unlock();
	runRequestCV.notify_one();
}

void ProcessRunner::start() {
	turn(true);
}

void ProcessRunner::stop() {
	turn(false);
}

bool ProcessRunner::isRunning() {
	return running;
}

bool ProcessRunner::awaitingValidation(QString & command) {
	command = validationCommand;
	return awaitValidation;
}

void ProcessRunner::validate() {
	std::unique_lock<std::mutex> lock(validateMutex);
	awaitValidation = false;
	lock.unlock();
	validateCV.notify_one();
}

bool ProcessRunner::askValidation(const QString & command) {
	std::unique_lock<std::mutex> lock(validateMutex);
	validationCommand = command;
	awaitValidation = true;
	validateCV.wait(lock, [&]{ return !awaitValidation; });
	//if stop requested while waiting, return false so that we can get out of treatProcessItem
	return runRequest;
}

void ProcessRunner::treatMoveProcessItem(int slot, ProcessItem * item) {
	int res;
	float current_pressure;
	std::vector<const char *> involved_chambers {"robot"};
	QString from = std::get<0>(item->getAttr("from"));
	QString to = std::get<0>(item->getAttr("to"));
	QString pressure = std::get<0>(item->getAttr("pressure"));
	QString temp = std::get<0>(item->getAttr("temp"));

	// heat off
	set_target_pid(c_ws->pid_ws, 0);
	set_voltage_heat_ps(c_ws->heat_ps_ws, 0);
	set_off_heat_ps(c_ws->heat_ps_ws);

	// if load-lock is involved, put in loading position
	if (!from.compare("load-lock") || !to.compare("load-lock")) {
		involved_chambers.push_back("ll");
		res = slot_move_lift_whclient(c_ws->whclient_ws, slot);
		if (res < 0) throw QString("error moving lift");
	}
	// if sputtering is involved, put in loading position
	if (!from.compare("sputtering") || !to.compare("sputtering")) {
		involved_chambers.push_back("sputt");
		res = move_theta_loading_holder_whclient(c_ws->whclient_ws, 0);
		if (res < 0) throw QString("error moving holder");
		stopProcessGas();
	}
	// put robot in loading position
	res = move_r_robot_whclient(c_ws->whclient_ws, 0);
	if (res < 0) throw QString("error moving robot");
	res = wait_while_busy_whclient(c_ws->whclient_ws, 60000000);
	if (res < 0) throw QString("timeout waiting for ready wafer handling");

	// wait for low pressure
	size_t ready_chambers = 0;
	while (1) {
		for (auto chamber: involved_chambers) {
			res = getPressureChamber(c_ws, chamber, &current_pressure);
			if (res < 0) throw QString("error reading chamber %1 pressure").arg(chamber);
			if (current_pressure <= pressure.toFloat()) ready_chambers++;
		}
		if (ready_chambers == involved_chambers.size()) break;
		if (runRequest == false) throw QString("stopped while waiting for transfer pressure");
		std::this_thread::sleep_for(std::chrono::milliseconds(500));
	}

	// wait for low temperature
	if (temp.compare("undef")) {
		// ramp -1 means fixed timeout defined in waitForTargetTemp
		waitForTargetTemp(temp.toFloat(), 0, 1, -1);
	}

	// open valve
	if (!from.compare("load-lock")) {
		res = llToRobotValveChangeState(c_ws, state_on, NULL);
		if (res < 0) throw QString("error opening valve");
	}
	if (!from.compare("sputtering")) {
		res = robotToSputtValveChangeState(c_ws, state_on, NULL);
		if (res < 0) throw QString("error opening valve");
	}
	sleep(2);

	// take from "from"
	res = get_station_robot_whclient(c_ws->whclient_ws, get_station_number_robot_whclient(c_ws->whclient_ws, from.toStdString().c_str()));
	if (res < 0) throw QString("error getting from station");
	res = wait_while_busy_whclient(c_ws->whclient_ws, 60000000);
	if (res < 0) throw QString("timeout waiting for ready wafer handling");

	// close valve
	if (!from.compare("load-lock")) {
		res = llToRobotValveChangeState(c_ws, state_off, NULL);
		if (res < 0) throw QString("error closing valve");
	}
	if (!from.compare("sputtering")) {
		res = robotToSputtValveChangeState(c_ws, state_off, NULL);
		if (res < 0) throw QString("error closing valve");
	}
	// open valve
	if (!to.compare("load-lock")) {
		res = llToRobotValveChangeState(c_ws, state_on, NULL);
		if (res < 0) throw QString("error opening valve");
	}
	if (!to.compare("sputtering")) {
		res = robotToSputtValveChangeState(c_ws, state_on, NULL);
		if (res < 0) throw QString("error opening valve");
	}
	sleep(2);

	// put on "to"
	res = put_station_robot_whclient(c_ws->whclient_ws, get_station_number_robot_whclient(c_ws->whclient_ws, to.toStdString().c_str()));
	if (res < 0) throw QString("error putting on station");
	res = wait_while_busy_whclient(c_ws->whclient_ws, 60000000);
	if (res < 0) throw QString("timeout waiting for ready wafer handling");

	// close valve
	if (!to.compare("load-lock")) {
		res = llToRobotValveChangeState(c_ws, state_off, NULL);
		if (res < 0) throw QString("error closing valve");
	}
	if (!to.compare("sputtering")) {
		res = robotToSputtValveChangeState(c_ws, state_off, NULL);
		if (res < 0) throw QString("error closing valve");
	}
	sleep(2);
}

void ProcessRunner::setProcessPressure(float pressure_goal, int ramp_time) {
	int res;
	float current_pressure, pressure, pressure_step=-1;

	if (ramp_time > 0) {
		res = sputtCapGaugePressure(c_ws, &current_pressure);
		if (res < 0) throw QString("error reading process pressure");

		pressure_step = (pressure_goal - current_pressure)/ramp_time;

		for (int i=0; i<ramp_time; i++) {
			pressure = current_pressure + pressure_step*i;
			setProcessPressure(pressure, 0);
		}
	}

	res = sputtVATTargetPChange(c_ws, pressure_goal);
	if (res < 0) throw QString::asprintf("error setting process pressure %.1e", pressure_goal);

	// wait for process pressure
	while (1) {
		res = sputtCapGaugePressure(c_ws, &current_pressure);
		if (res < 0) throw QString("error reading process pressure");
		if (abs(current_pressure-pressure_goal)/pressure_goal <= 3e-2) break;
		if (runRequest == false) throw QString::asprintf("stopped while waiting for process pressure %.1e", pressure_goal);
		std::this_thread::sleep_for(std::chrono::milliseconds(500));
	}
}

void ProcessRunner::setProcessGas(QString gasName, float processGasFlow, bool (*sputtToGasValveChangeState)(struct client_workspace *, char, void *), bool (*sputtMFCChangeFlow)(struct client_workspace *, float), int8_t * gasValve, float * gasFlow) {
	int res;
	processGasFlow = std::max(processGasFlow, 0.0f);
	const bool gasUsed = processGasFlow > 0.01;
	const char expectedState = gasUsed ? state_on : state_off;
	res = sputtToGasValveChangeState(c_ws, gasUsed ? state_on : state_off, NULL);
	if (res < 0) throw QString("error %1 %2 valve").arg(gasUsed ? "opening" : "closing").arg(gasName);
	std::this_thread::sleep_for(std::chrono::seconds(2));
	if (*gasValve != expectedState) throw QString("error checking %1 %2 valve").arg(gasUsed ? "open" : "closed").arg(gasName);
	res = sputtMFCChangeFlow(c_ws, processGasFlow);
	if (res < 0) throw QString("error setting %1 flow").arg(gasName);
	while (1 && processGasFlow != 0) {
		if (abs(*gasFlow - processGasFlow)/processGasFlow <= 0.05) break;
		if (runRequest == false) throw QString("stopped while waiting for %1 flow").arg(gasName);
		std::this_thread::sleep_for(std::chrono::milliseconds(500));
	}

}

void ProcessRunner::stopProcessGas() {
	int res;
	struct chamber * sputtChamber = nullptr;
	struct sputt_workspace * sputtChamber_specific;
	for (int i=0; i<c_ws->ws->num_chambers; i++) {
		if (!strcmp(c_ws->ws->chambers[i]->name, "sputt")) {
			sputtChamber = c_ws->ws->chambers[i];
			sputtChamber_specific = (struct sputt_workspace *) sputtChamber->specific;
			break;
		}
	}

	if (!sputtChamber) throw("unable to find sputtering chamber");

	// if in regulation mode or open, then open
	if (sputtChamber->closed_to_cryo_v != state_off) {
		res = sputtToCryoValveChangeState(c_ws, state_on, NULL);
		if (res < 0) throw QString("error opening cryo valve");
	}

	res = sputtArMFCChangeFlow(c_ws, 0);
	if (res < 0) throw QString("error setting Ar flow");
	res = sputtO2MFCChangeFlow(c_ws, 0);
	if (res < 0) throw QString("error setting O2 flow");
	res = sputtN2MFCChangeFlow(c_ws, 0);
	if (res < 0) throw QString("error setting N2 flow");

	std::this_thread::sleep_for(std::chrono::seconds(5));

	res = sputtToArValveChangeState(c_ws, state_off, NULL);
	if (res < 0) throw QString("error closing Ar line");
	res = sputtToO2ValveChangeState(c_ws, state_off, NULL);
	if (res < 0) throw QString("error closing O2 line");
	res = sputtToN2ValveChangeState(c_ws, state_off, NULL);
	if (res < 0) throw QString("error closing N2 line");

	std::this_thread::sleep_for(std::chrono::seconds(2));

	//TODO: while not timeout, check
	if (sputtChamber_specific->Ar_v != state_off) throw QString("error checking closed Ar valve");
	if (sputtChamber_specific->O2_v != state_off) throw QString("error checking closed O2 valve");
	if (sputtChamber_specific->N2_v != state_off) throw QString("error checking closed N2 valve");
}

void ProcessRunner::treatLayerProcessItem(ProcessItem * item) {
	int res, seconds;
	float process_time_freq=0, process_time_angle=0, current_pressure, process_pressure, process_pre_sputtering=-1, process_pressure_ignition=-1, process_freq_sh=0, process_angle_sh=0, process_pressure_residual=-1;
	float holder_velocity, process_flow_Ar, process_flow_O2, process_flow_N2;
	uint8_t shutters;
	struct shuttertable_workspace * st_ws;
	std::vector<int> pp_ids;
	std::vector<QString> layer_materials;
	layer_materials.push_back(std::get<0>(item->getAttr("ps1_material")));
	layer_materials.push_back(std::get<0>(item->getAttr("ps2_material")));
	layer_materials.push_back(std::get<0>(item->getAttr("ps3_material")));
	layer_materials.push_back(std::get<0>(item->getAttr("ps4_material")));
	layer_materials.push_back(std::get<0>(item->getAttr("ps5_material")));
	layer_materials.push_back(std::get<0>(item->getAttr("ps6_material")));
	std::vector<float> layer_regvalues;
	layer_regvalues.push_back(std::get<0>(item->getAttr("ps1_regvalue")).toFloat());
	layer_regvalues.push_back(std::get<0>(item->getAttr("ps2_regvalue")).toFloat());
	layer_regvalues.push_back(std::get<0>(item->getAttr("ps3_regvalue")).toFloat());
	layer_regvalues.push_back(std::get<0>(item->getAttr("ps4_regvalue")).toFloat());
	layer_regvalues.push_back(std::get<0>(item->getAttr("ps5_regvalue")).toFloat());
	layer_regvalues.push_back(std::get<0>(item->getAttr("ps6_regvalue")).toFloat());
	if (layer_materials.size() != layer_regvalues.size()) throw QString("bug at ProcessRunner::treatLayerProcessItem");
	const QString & layer_pre_sputtering = std::get<0>(item->getAttr("time_pre"));
	const QString & layer_time_freq = std::get<0>(item->getAttr("time_freq"));
	const QString & layer_time_angle = std::get<0>(item->getAttr("time_angle"));
	const QString & layer_pressure = std::get<0>(item->getAttr("pressure"));
	const QString & layer_pressure_ignition = std::get<0>(item->getAttr("pressure_ignition"));
	const QString & layer_flow_Ar = std::get<0>(item->getAttr("flow_Ar"));
	const QString & layer_flow_O2 = std::get<0>(item->getAttr("flow_O2"));
	const QString & layer_flow_N2 = std::get<0>(item->getAttr("flow_N2"));
	const QString & layer_freq_sh = std::get<0>(item->getAttr("freq_sh"));
	const QString & layer_angle_sh = std::get<0>(item->getAttr("angle_sh"));
	const QString & layer_pressure_residual = std::get<0>(item->getAttr("pressure_residual"));
	const QString & layer_temp_target = std::get<0>(item->getAttr("temp"));

	float process_temp_target = -1;
	if (layer_temp_target.compare("undef")) process_temp_target = layer_temp_target.toFloat();
	float process_temp_ramp = get_float_value_config(c_ws->ws->config, "pid_ramp");

	process_pressure = layer_pressure.toFloat();
	process_flow_Ar = layer_flow_Ar.toFloat();
	process_flow_O2 = layer_flow_O2.toFloat();
	process_flow_N2 = layer_flow_N2.toFloat();
	if (layer_pressure_residual.compare("none"))	process_pressure_residual = layer_pressure_residual.toFloat();
	if (layer_pre_sputtering.compare("undef"))	process_pre_sputtering = layer_pre_sputtering.toFloat();
	if (layer_pressure_ignition.compare("undef"))	process_pressure_ignition = layer_pressure_ignition.toFloat();

	if (layer_time_freq.compare("undef")) {
		process_time_freq = layer_time_freq.toFloat();
		process_freq_sh = layer_freq_sh.toFloat();
	}
	if (layer_time_angle.compare("undef"))	{
		process_time_angle = layer_time_angle.toFloat();
		process_angle_sh = layer_angle_sh.toFloat();
	}

	// determine plasma sources
	shutters = 0;
	for (size_t i=0; i<layer_materials.size(); i++) {
		if (!layer_materials[i].compare("undef")) continue;
		int source_nb = -1;
		for (int j=0; j<8 && j<c_ws->nb_sputt_sources; j++) { // 8 because 8-bit
			if (!QString(c_ws->sputt_sources[j]).compare(layer_materials[i])) {
				shutters |= 1 << j;
				source_nb = j;
				break;
			}
		}
		if (source_nb == -1) throw QString("requested material %1 not found").arg(layer_materials[i]);
		pp_ids.push_back(i);
		res = set_power_prclient(c_ws->prclient_ws, source_nb + 1, i + 1);
		if (res < 0) throw QString("error routing power supply %1 to source %2").arg(i+1).arg(source_nb+1);
		logger.addProcessCondition(ProcessCondition(layer_materials[i], source_nb, i, process_pressure, 0, layer_regvalues[i]/1000., 1));
	}
	if (shutters == 0) throw QString("requested materials not found");
	pdebug("layer: shutters: %02x\n", shutters);

	// close all shutters
	res = stop_table_shutterclient(c_ws->shutterclient_ws);
	if (res < 0) throw QString("error stopping shutter table");
	st_ws = init_shuttertable_shutterclient(1);
	new_event_command_shutterclient(st_ws, 0, 0);
	res = submit_table_shutterclient(c_ws->shutterclient_ws, st_ws);
	if (res < 0) throw QString("error submitting shutter table");
	res = start_table_shutterclient(c_ws->shutterclient_ws);
	if (res < 0) throw QString("error starting shutter commander");
	res = wait_while_shuttering_shutterclient(c_ws->shutterclient_ws, &runRequest, 500000);
	if (res < 0) throw QString("error waiting for shuttering to end");
	free_shuttertable_shutterclient(st_ws);

	//TODO check all shutters off

	struct chamber * sputtChamber;
	struct sputt_workspace * sputtChamber_specific;
	for (int i=0; i<c_ws->ws->num_chambers; i++) {
		if (!strcmp(c_ws->ws->chambers[i]->name, "sputt")) {
			sputtChamber = c_ws->ws->chambers[i];
			sputtChamber_specific = (struct sputt_workspace *) sputtChamber->specific;
			break;
		}
	}

	// wait for low pressure
	if (process_pressure_residual != -1) {
		stopProcessGas();
		while (1) {
			res = getPressureChamber(c_ws, "sputt", &current_pressure);
			if (res < 0) throw QString("error reading process chamber pressure");
			if (current_pressure <= layer_pressure_residual.toFloat()) break;
			if (runRequest == false) throw QString("stopped while waiting for residual pressure");
			std::this_thread::sleep_for(std::chrono::milliseconds(500));
		}
	}

	// zero capacitive gauge
	//if (askValidation("sputtCapGaugeZero(c_ws);")) {
	//	res = sputtCapGaugeZero(c_ws, 0, NULL);
	//	if (res < 0) throw QString("error zeroing capacitive gauge");
	//} else return;

	try {
		if (process_pressure_residual != -1) {
			res = sputtArMFCZeroFlow(c_ws);
			if (res < 0) throw QString("error zeroing Ar MFC");
			res = sputtO2MFCZeroFlow(c_ws);
			if (res < 0) throw QString("error zeroing O2 MFC");
			res = sputtN2MFCZeroFlow(c_ws);
			if (res < 0) throw QString("error zeroing N2 MFC");
			std::this_thread::sleep_for(std::chrono::seconds(10));
		}

		if (process_temp_target != -1) {
			// set heating ramp
			set_ramp_pid(c_ws->pid_ws, process_temp_ramp);

			// turn on heating power supply
			bool state;
			if (get_state_heat_ps(c_ws->heat_ps_ws, &state) < 0) throw QString("error getting heat_ps state");
			if (state == false && process_temp_target != 0) {
				if (set_voltage_heat_ps(c_ws->heat_ps_ws, 0) < 0) throw QString("error setting heat_ps voltage");
				if (set_on_heat_ps(c_ws->heat_ps_ws) < 0) throw QString("error turning on heat_ps");
			}

			// go to target temp
			set_target_pid(c_ws->pid_ws, process_temp_target);
			if (process_temp_target != 0) waitForTargetTemp(process_temp_target, get_float_value_config(c_ws->ws->config, "heat_temp_tol"), get_int_value_config(c_ws->ws->config, "heat_temp_tol_dt"), process_temp_ramp);
		}


		// set process gas flow
		setProcessGas("Ar", process_flow_Ar, sputtToArValveChangeState, sputtArMFCChangeFlow, &sputtChamber_specific->Ar_v, &c_ws->Ar_mfc_flow);
		setProcessGas("O2", process_flow_O2, sputtToO2ValveChangeState, sputtO2MFCChangeFlow, &sputtChamber_specific->O2_v, &c_ws->O2_mfc_flow);
		setProcessGas("N2", process_flow_N2, sputtToN2ValveChangeState, sputtN2MFCChangeFlow, &sputtChamber_specific->N2_v, &c_ws->N2_mfc_flow);

		// set process pressure
		if (process_pressure_ignition != -1) setProcessPressure(process_pressure_ignition, 0);
		else setProcessPressure(process_pressure, 0);

		// turn on plasma power
		for (auto pp_i: pp_ids) {
			res = set_reg_ppclient(c_ws->ppclient_ws, pp_i, 0);
			if (res < 0) throw QString::asprintf("error setting current regulation on plasma power supply %d", pp_i);
			res = set_value_reg_ppclient(c_ws->ppclient_ws, pp_i, 0, layer_regvalues[pp_i]/1000.);
			if (res < 0) throw QString::asprintf("error setting current value to %d mA on plasma power supply %d", (int) layer_regvalues[pp_i]/1000, pp_i);
			res = power_on_ppclient(c_ws->ppclient_ws, pp_i);
			if (res == -4) throw QString("insufficient wafer flow");
			if (res < 0) throw QString::asprintf("error starting plasma power supply %d", pp_i);
			/*
			seconds = 0;
			while (seconds < 10) {
				if (!get_error_readings_ppclient(c_ws->ppclient_ws, pp_i) && get_bool_reading_ppclient(c_ws->ppclient_ws, pp_i, 4) && get_bool_reading_ppclient(c_ws->ppclient_ws, pp_i, 5)) break;
				if (runRequest == false) throw QString("stopped while waiting for plasma");
				std::this_thread::sleep_for(std::chrono::seconds(1));
				seconds++;
			}
			if (get_error_readings_ppclient(c_ws->ppclient_ws, pp_i)) throw QString("error reading plasma power readings");
			if (!get_bool_reading_ppclient(c_ws->ppclient_ws, pp_i, 4) || !get_bool_reading_ppclient(c_ws->ppclient_ws, pp_i, 5)) throw QString("unable to start plasma");
			*/
		}

		// set process pressure
		if (process_pressure_ignition != -1) setProcessPressure(process_pressure, 5);

		// home
		res = prepare_home_holder_whclient(c_ws->whclient_ws);
		if (res < 0) throw QString("error moving holder closer to home");

		// pre-sputtering
		if (process_pre_sputtering > 1e-1) {
			seconds = 0;
			while (seconds < process_pre_sputtering) {
				if (runRequest == false) throw QString("stopped while pre-sputtering");
				std::this_thread::sleep_for(std::chrono::seconds(1));
				seconds++;
			}
		}

		// wait for holder not busy
		res = wait_while_busy_holder_whclient(c_ws->whclient_ws, 60000000);
		if (res < 0) throw QString("timeout waiting for holder closer to home");
		// home holder
		res = home_holder_whclient(c_ws->whclient_ws);
		if (res < 0) throw QString("error homing holder");

		// shutter angle
		if (process_time_angle > 1e-2) {
			// set angle
			if (process_time_angle > 1e-2) {
				res = move_theta_holder_whclient(c_ws->whclient_ws, process_angle_sh);
				if (res < 0) throw QString("error moving holder to process angle");
				res = wait_while_busy_holder_whclient(c_ws->whclient_ws, 60000000);
				if (res < 0) throw QString("timeout waiting for holder position");
			}

			// shutter angle
			st_ws = init_shuttertable_shutterclient(2);
			new_event_command_shutterclient(st_ws, 0, shutters);
			new_event_command_shutterclient(st_ws, process_time_angle, 0);
			res = submit_table_shutterclient(c_ws->shutterclient_ws, st_ws);
			if (res < 0) {
				free_shuttertable_shutterclient(st_ws);
				throw QString("error submitting shutter table");
			}
			res = start_table_shutterclient(c_ws->shutterclient_ws);
			if (res < 0) {
				free_shuttertable_shutterclient(st_ws);
				throw QString("error starting shutter commander");
			}

			res = wait_while_shuttering_shutterclient(c_ws->shutterclient_ws, &runRequest, process_time_angle+5); // allow 5 more second for timeout
			free_shuttertable_shutterclient(st_ws);
			if (res < 0) throw QString("error waiting for shuttering to end");
			if (res == 1) throw QString("stopped while depositing");
		}

		// start holder rotation
		if (process_time_freq > 1e-2) {
			res = move_omega_holder_whclient(c_ws->whclient_ws, process_freq_sh);
			if (res < 0) throw QString("error setting holder speed");
			res = wait_while_busy_holder_whclient(c_ws->whclient_ws, 20000000);
			if (res < 0) throw QString("timeout waiting for holder speed");

			res = get_velocity_holder_whclient(c_ws->whclient_ws, &holder_velocity);
			if (res < 0) throw QString("error getting holder velocity");
			qDebug() << holder_velocity << process_freq_sh << abs(holder_velocity - process_freq_sh)/process_freq_sh;
			if (abs(holder_velocity - process_freq_sh)/process_freq_sh > 0.1) throw QString("unable to get holder to speed");

			// shutter freq
			st_ws = init_shuttertable_shutterclient(2);
			new_event_command_shutterclient(st_ws, 0, shutters);
			new_event_command_shutterclient(st_ws, process_time_freq, 0);
			res = submit_table_shutterclient(c_ws->shutterclient_ws, st_ws);
			if (res < 0) {
				free_shuttertable_shutterclient(st_ws);
				throw QString("error submitting shutter table");
			}
			res = start_table_shutterclient(c_ws->shutterclient_ws);
			if (res < 0) {
				free_shuttertable_shutterclient(st_ws);
				throw QString("error starting shutter commander");
			}

			res = wait_while_shuttering_shutterclient(c_ws->shutterclient_ws, &runRequest, process_time_freq+5); // allow 5 more second for timeout
			free_shuttertable_shutterclient(st_ws);
			if (res < 0) throw QString("error waiting for shuttering to end");
			if (res == 1) throw QString("stopped while depositing");
		}

		// allow shutters to close (typ. < 100ms)
		std::this_thread::sleep_for(std::chrono::milliseconds(500));

		// turn off plasma power
		for (auto pp_i: pp_ids) {
			res = power_off_ppclient(c_ws->ppclient_ws, pp_i);
			if (res < 0) throw QString::asprintf("error stopping plasma power supply %d", pp_i);
			//TODO check power off
		}

		// stop holder rotation without awaiting stop
		res = stop_omega_holder_whclient(c_ws->whclient_ws, false);
		if (res < 0) throw QString("error stopping sample holder");

		// unset regulation pressure
		res = sputtToCryoValveChangeState(c_ws, state_on, NULL);
		if (res < 0) throw QString("error opening sputtering to cryopump valve");
		while (1) {
			if (sputtChamber->closed_to_cryo_v == state_on) break;
			if (runRequest == false) throw QString("stopped while waiting for open regulation valve");
			std::this_thread::sleep_for(std::chrono::milliseconds(500));
		}

		// process gases stopped at treatMoveProcessItem if necessary

		// wait until holder really stopped
		res = stop_omega_holder_whclient(c_ws->whclient_ws, true);
		if (res < 0) throw QString("error stopping sample holder");

	} catch (const QString & exception) {
		// if error, put system in safe condition and throw exception again
		output->addItem(QString("stopping process..."));
		auto item = output->item(output->count() - 1);
		item->setForeground(red);

		stopProcess(pp_ids);

		throw exception;
	}

	/*
	if (askValidation("")) {
		res =
		if (res < 0) throw QString("error setting Ar flow");
	} else return;
	*/
}

void ProcessRunner::stopProcess(const std::vector<int> & pp_ids) {
	// close all shutters
	stop_table_shutterclient(c_ws->shutterclient_ws);
	struct shuttertable_workspace * st_ws;
	st_ws = init_shuttertable_shutterclient(1);
	new_event_command_shutterclient(st_ws, 0, 0);
	submit_table_shutterclient(c_ws->shutterclient_ws, st_ws);
	start_table_shutterclient(c_ws->shutterclient_ws);
	wait_while_shuttering_shutterclient(c_ws->shutterclient_ws, &runRequest, 500000);
	free_shuttertable_shutterclient(st_ws);
	stop_table_shutterclient(c_ws->shutterclient_ws);

	// heat off
	set_target_pid(c_ws->pid_ws, 0);
	set_voltage_heat_ps(c_ws->heat_ps_ws, 0);
	set_off_heat_ps(c_ws->heat_ps_ws);

	// plasma power off
	for (auto pp_i: pp_ids) power_off_ppclient(c_ws->ppclient_ws, pp_i);

	// gas off
	stopProcessGas();

	// pumping on
	sputtToCryoValveChangeState(c_ws, state_on, NULL);

	// sample holder stop
	stop_omega_holder_whclient(c_ws->whclient_ws, true);
}

void ProcessRunner::treatGoProcessItem(int item_i, ProcessItem * item, int & next_item) {
	for (auto & loop : loops) {
		if (std::get<0>(loop) != item_i) continue;
		std::get<1>(loop)--;
		if (std::get<1>(loop) > 0) next_item = std::get<2>(loop);
		else loops.remove(loop);
		return;
	}
	const QString & to = std::get<0>(item->getAttr("to"));
	const QString & times = std::get<0>(item->getAttr("times"));
	int repetitions = times.toInt();
	next_item = to.toInt() - 1; // to starts at 1, not 0
	if (next_item < 0) throw QString("invalid destination of go command");
	loops.push_back(std::make_tuple(item_i, repetitions, next_item));
}

void ProcessRunner::waitForTargetTemp(float temp_target, float temp_tol, int dt, float temp_ramp) {
	std::deque<float> temps;
	float temp;
	if (get_temp_optris(c_ws->optris_ws, &temp) < 0) throw QString("error getting start pyrometer temperature");

	int nb_temps = dt; // because each step is 1 second
	// get to target temp
	int target_timeout;
	if (temp_ramp >= 0 && temp < temp_target) {
		//heating
		target_timeout = 10 * fabsf(temp - temp_target) / temp_ramp;
	} else {
		//cooling
		target_timeout = 3600;
	}
	int seconds = 0;
	while (seconds < target_timeout) {
		if (runRequest == false) throw QString("stopped while waiting for target temperature");
		if (get_temp_optris(c_ws->optris_ws, &temp) < 0) throw QString("error getting pyrometer temperature");
		temps.push_back(temp);
		if (temps.size() > nb_temps) temps.pop_front();
		if (temps.size() == nb_temps) {
			float avg_temp = std::accumulate(temps.begin(), temps.end(), (float) 0) / temps.size();
			if (temp_ramp >=0) {
				// heating
				if (fabsf(avg_temp - temp_target) < temp_tol) break;
			} else {
				// cooling
				if (avg_temp < temp_target) break;
			}
		}
		std::this_thread::sleep_for(std::chrono::seconds(1));
		seconds++;
	}
	if (seconds >= target_timeout) throw QString("timeout while waiting for target temperature");
}

void ProcessRunner::treatTempProcessItem(ProcessItem * item) {
	const QString & temp_ramp = std::get<0>(item->getAttr("temp_ramp"));
	const QString & temp_target = std::get<0>(item->getAttr("temp_target"));
	const QString & time_freq = std::get<0>(item->getAttr("time_freq"));
	const QString & freq_sh = std::get<0>(item->getAttr("freq_sh"));
	float process_temp_target = temp_target.toFloat();
	float process_time_freq = time_freq.toFloat();
	float process_temp_ramp;

	if (temp_ramp.compare("undef")) process_temp_ramp = temp_ramp.toFloat();
	else process_temp_ramp = get_float_value_config(c_ws->ws->config, "pid_ramp");
	if (process_temp_ramp <= 0) process_temp_ramp = get_float_value_config(c_ws->ws->config, "pid_ramp");
	set_ramp_pid(c_ws->pid_ws, process_temp_ramp);

	try {
		if (freq_sh.compare("undef")) {
			float process_freq_sh = freq_sh.toFloat();
			if (move_omega_holder_whclient(c_ws->whclient_ws, process_freq_sh) < 0) throw QString("error setting holder speed");
			if (wait_while_busy_holder_whclient(c_ws->whclient_ws, 20000000) < 0) throw QString("timeout waiting for holder speed");
			float holder_velocity;
			if (get_velocity_holder_whclient(c_ws->whclient_ws, &holder_velocity) < 0) throw QString("error getting holder velocity");
			if (abs(holder_velocity - process_freq_sh)/process_freq_sh > 0.1) throw QString("unable to get holder to speed");
		}

		bool state;
		if (get_state_heat_ps(c_ws->heat_ps_ws, &state) < 0) throw QString("error getting heat_ps state");
		if (state == false) {
			if (set_voltage_heat_ps(c_ws->heat_ps_ws, 0) < 0) throw QString("error setting heat_ps voltage");
			if (set_on_heat_ps(c_ws->heat_ps_ws) < 0) throw QString("error turning on heat_ps");
		}

		// go to target temp
		set_target_pid(c_ws->pid_ws, process_temp_target);
		waitForTargetTemp(process_temp_target, get_float_value_config(c_ws->ws->config, "heat_temp_tol"), get_int_value_config(c_ws->ws->config, "heat_temp_tol_dt"), process_temp_ramp);

		// wait for process_time_freq
		int seconds = 0;
		while (seconds < process_time_freq) {
			if (runRequest == false) throw QString("stopped while heating");
			std::this_thread::sleep_for(std::chrono::seconds(1));
			seconds++;
		}
	} catch (const QString & exception) {
		// if error, put system in safe condition and throw exception again
		output->addItem(QString("stopping process..."));
		auto item = output->item(output->count() - 1);
		item->setForeground(red);

		stopProcess(std::vector<int>{});
		throw exception;
	}
}

void ProcessRunner::treatProcessItem(bool treat, int slot, int item_i, ProcessItem * item, int & go_next_item_i) {
	go_next_item_i = -1;
	if (!treat) {
		item->check(c_ws->ws->config);
		return;
	}
	if (!item->name.compare("move")) {
		//qDebug() << "move" << std::get<0>(item->getAttr("from")) << "to" << std::get<0>(item->getAttr("to"));
		treatMoveProcessItem(slot, item);
	} else if (!item->name.compare("layer")) {
		//qDebug() << "layer" << std::get<0>(item->getAttr("material"));
		treatLayerProcessItem(item);
	} else if (!item->name.compare("go")) {
		//qDebug() << "go";
		treatGoProcessItem(item_i, item, go_next_item_i);
	} else if (!item->name.compare("temp")) {
		//qDebug() << "temp";
		treatTempProcessItem(item);
	}
}
