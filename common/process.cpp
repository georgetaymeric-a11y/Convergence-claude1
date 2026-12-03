#include "process.h"

Process::Process(QFile * file) {
	QDomDocument xml;
	QMessageBox msgBox;
	if (file == nullptr) return;
	if (!xml.setContent(file)) {
		msgBox.setText("XML syntax error in file");
		msgBox.exec();
		return;
	}

	QDomElement docElem = xml.documentElement();
	QDomNode n = docElem.firstChild();
	while (!n.isNull()) {
		QDomElement e = n.toElement();
		if (!e.isNull()) {
			ProcessItem * processItem = new ProcessItem(e);
			items.push_back(processItem);
		}
		n = n.nextSibling();
	}
}

Process::~Process() {
	for (auto item : items) delete item;
}

QString Process::getXML() {
	QDomDocument xml;
	QDomElement processItem;
	QDomElement processItemAttr;
	QDomText value;
	QDomElement process = xml.createElement("process");
	for (auto item : items) {
		processItem = xml.createElement(item->name);
		if (item->attribs.size() == 0) {
			value = xml.createTextNode(item->value);
			processItem.appendChild(value);
		} else {
			for (auto attrib : item->attribs) {
				processItemAttr = xml.createElement(std::get<0>(attrib));
				value = xml.createTextNode(std::get<1>(attrib));
				processItemAttr.appendChild(value);
				processItem.appendChild(processItemAttr);
			}
		}
		process.appendChild(processItem);
	}
	xml.appendChild(process);
	return xml.toString();
}
