#include "processlogger.h"

#include <thread>
#include <iomanip>
#include <sstream>

#include <QDir>
#include <QDebug>

bool withinRange(float value, float goal, float percentage) {
	return fabs((goal-value)/goal) < percentage/100;
}

ProcessCondition::ProcessCondition(QString material, int source_nb, int plasma_power, float pressure, int reading_i, float reading, int readingMean_i):
        material(material), source_nb(source_nb), plasma_power(plasma_power), pressure(pressure), reading_i(reading_i), reading(reading), readingMean_i(readingMean_i), mean(0), M2(0), count(0) {
}

bool ProcessCondition::operator==(const ProcessCondition & lhs) {
	if (material == lhs.material &&
	    source_nb == lhs.source_nb &&
	    plasma_power == lhs.plasma_power &&
	    withinRange(pressure, lhs.pressure, 0.1) &&
	    reading_i == lhs.reading_i &&
	    withinRange(reading, lhs.reading, 0.1) &&
	    readingMean_i == lhs.readingMean_i) return true;
	else return false;
}

ProcessLogger::ProcessLogger(struct client_workspace * c_ws): c_ws(c_ws), logFile(nullptr), logging(false) {
	QDir::home().mkpath("log");
	std::thread processRunnerThread(&ProcessLogger::thread, this);
	processRunnerThread.detach();
}

ProcessLogger::~ProcessLogger() {
	delete logFile;
}

void ProcessLogger::thread() {
	int res;
	int i, j;
	std::chrono::system_clock::time_point currentTime;
	std::chrono::duration<float> currentTimeRel;
	QString line;
	float reading;
	float pp_reading[10][4];//TODO create get_nb_readings_ppclient?
	float capGaugePressure;
	uint8_t shutters;
	line.reserve(1024);
	while (true) {
		// while not logging, wait
		{
			std::unique_lock<std::mutex> lock(loggingMutex);
			loggingCV.wait(lock, [&]{ return logging; });
		}
		if (logFile == nullptr) {
			qDebug() << "turning logging off";
			stop();
			break;
		}
		line.resize(0);
		//time
		currentTime = std::chrono::system_clock::now();
		currentTimeRel = std::chrono::duration_cast<std::chrono::seconds>(currentTime - startTime);
		line += QString::asprintf("%.1f\t", currentTimeRel.count());
		//chamber pressure
		res = getPressureChamber(c_ws, "sputt", &reading);
		if (res < 0) throw QString("error reading chamber pressure");
		line += QString::asprintf("%.2e\t", reading);
		//process pressure
		res = sputtCapGaugePressure(c_ws, &reading);
		if (res < 0) throw QString("error reading process chamber pressure");
		capGaugePressure = reading;
		line += QString::asprintf("%.2e\t", reading);
		//flows
		line += QString::asprintf("%.1f\t%.1f\t%.1f\t", c_ws->Ar_mfc_flow, c_ws->O2_mfc_flow, c_ws->N2_mfc_flow);
		//holder omega
		res = get_velocity_holder_whclient(c_ws->whclient_ws, &reading);
		if (res < 0) throw QString("error reading holder velocity");
		line += QString::asprintf("%.1f\t", reading);
		//shutters
		shutters = get_shutters_shutterclient(c_ws->shutterclient_ws, nullptr);
		for (auto i=0; i<8; i++) line += ((shutters >> i) & 1) ? "1" : "0";
		line += "\t";
		//plasma power
		for (i=0; i<c_ws->ppclient_ws->nb_plasma_power; i++) {
			for (j=0; j<4; j++) {
				reading = get_float_reading_ppclient(c_ws->ppclient_ws, i, j);
				pp_reading[i][j] = reading;
				line += QString::asprintf("%.3e\t", reading);
			}
		}
		//temperature
		res = get_temp_optris(c_ws->optris_ws, &reading);
		if (res < 0) throw QString("error reading substrate temperature");
		line += QString::asprintf("%.1f\t", reading);

		line += "\n";
		if (logFile != nullptr) logFile->write(line.toStdString().c_str());

		for (auto & processCondition : processConditions) {
			// if shutter closed, continue
			if (((shutters >> processCondition.source_nb) & 1) == 0) continue;
			// if not at pressure, continue
			if (!withinRange(capGaugePressure, processCondition.pressure, 1.0)) continue;
			// if not at reading, continue
			reading = pp_reading[processCondition.plasma_power][processCondition.reading_i];
			if (!withinRange(reading, processCondition.reading, 1.0)) continue;

			float newValue = pp_reading[processCondition.plasma_power][processCondition.readingMean_i];
			processCondition.count++;
			float delta = newValue - processCondition.mean;
			processCondition.mean += delta/processCondition.count;
			float newDelta = newValue - processCondition.mean;
			processCondition.M2 += delta * newDelta;
			qDebug() << "newValue" << newValue << "count" << processCondition.count << "delta" << delta << "mean" << processCondition.mean << "newDelta" << newDelta << "M2" << processCondition.M2;
		}

		sleep(1);
	}
}

void ProcessLogger::turn(bool state) {
	std::unique_lock<std::mutex> lock(loggingMutex);
	logging = state;
	if (state) {
		startTime = std::chrono::system_clock::now();
		if (logFile == nullptr) throw std::runtime_error("logFile is null");
		if (!logFile->open(QFile::WriteOnly | QFile::Text | QFile::Append | QIODevice::Unbuffered)) throw QString("error opening log file ") + logFileName;
		QString header;
		header.reserve(2048);
		header += "# log: " + logFileName + "\n";
		header += "# slot: " + QString::asprintf("%c (%d)", 'A' + slot - 1, slot) + "\n";
		header += "# process: " + processFileName + "\n";
		auto lines = process->getXML().split("\n");
		for (auto line: lines) header += "#\t" + line + "\n";
		header += "#t(s)\tp(hPa)\tp(hPa)\tAr(sccm)\tO2(sccm)\tN2(sccm)\tomega(Hz)\tshutters\n";
		logFile->write(header.toStdString().c_str());
	} else {
		if (logFile != nullptr) {
			QString line;
			if (!processConditions.empty() > 0) {
				line = QString::asprintf("#material\tplasma_power\tpressure\tplasmaparam\tmean\t\tstd\tcount\tM2\n");
				logFile->write(line.toStdString().c_str());
			}
			for (auto processCondition : processConditions) {
				line = "#";
				line += QString::asprintf("%-8s\t", processCondition.material.toStdString().c_str());
				line += QString::asprintf("%-12s\t", get_name_ppclient(c_ws->ppclient_ws, processCondition.plasma_power));
				line += QString::asprintf("%.3e\t", processCondition.pressure);
				line += QString::asprintf("%.3e\t", processCondition.reading);
				line += QString::asprintf("%.3e\t", processCondition.mean);
				line += QString::asprintf("%.3e\t", sqrtf(processCondition.M2/(processCondition.count - 1)));
				line += QString::asprintf("%d\t", processCondition.count);
				line += QString::asprintf("%.3e\t", processCondition.M2);
				line += "\n";
				logFile->write(line.toStdString().c_str());
			}
			logFile->close();
			logFile = nullptr;
		}
	}
	lock.unlock();
	loggingCV.notify_one();
}

void ProcessLogger::start(int slot, QString processFileName, Process * process, QString processName) {
	std::stringstream timeString;
	std::time_t now_t = std::time(nullptr);
	std::tm now_tm = *std::localtime(&now_t);
	timeString << std::put_time(&now_tm, "%Y%m%d%H%M%S");
	//QFileInfo logFI(fileName);
	//this->logFileName = QDir::homePath() + logFI.absolutePath() + "/" + timeString.str().c_str() + "_" + logFI.completeBaseName() + "_" + processName + ".log";
	logFileName = QDir::homePath() + "/log/" + timeString.str().c_str() + "_" + processName + ".log";
	if (logFile != nullptr) delete logFile;
	logFile = new QFile(logFileName);
	this->slot = slot;
	this->processFileName = processFileName;
	this->process = process;
	this->processConditions.clear();
	turn(true);
}

void ProcessLogger::stop() {
	turn(false);
}

void ProcessLogger::addProcessCondition(ProcessCondition newProcessCondition) {
	for (auto & processCondition : processConditions) {
		if (processCondition == newProcessCondition) return;
	}
	processConditions.push_back(newProcessCondition);
}
