#include "processitemview.h"

ProcessItemView::ProcessItemView(ProcessItem * processItem, QListWidget * parent, int row): processItem(processItem) {
	setText(getItemString());
	QFont f("undef");
	f.setStyleHint(QFont::Monospace);
	setFont(f);
	if (!processItem->name.compare("move"))		setForeground(QColor("#006400"));
	else if (!processItem->name.compare("layer"))	setForeground(QColor("#00008b"));
	else if (!processItem->name.compare("go"))	setForeground(QColor("#8b0000"));
	if (parent != nullptr) parent->insertItem(row, this);
}

ProcessItemView::ProcessItemView(ProcessItem * processItem, QListWidget * parent): ProcessItemView(processItem, parent, parent->count()) {
}

QString ProcessItemView::getItemString() {
	return ProcessItemView::getItemString(processItem);
}

QString ProcessItemView::getItemString(ProcessItem * item) {
	bool inverse;
	QString string = item->name;
	if (!item->value.isNull() && item->value.compare("")) {
		string.append(QString(" %1").arg(item->value));
		if (item->valueUnits.compare("")) {
			string.append(QString(" %1 |").arg(item->valueUnits));
		}
	}
	for (auto it = item->attribs.begin(); it != item->attribs.end(); it++) {
		QString & attrName  = std::get<0>(*it);
		QString & attrValue = std::get<1>(*it);
		QString & attrUnits = std::get<2>(*it);
		inverse = !item->name.compare("go") && !attrName.compare("times");
		if (attrValue.compare("")) {
			if (inverse)	string.append(QString(" | %1 %2").arg(attrValue, 2).arg(attrName));
			else		string.append(QString(" | %1 %2").arg(attrName).arg(attrValue, 3));
			if (attrUnits.compare("")) {
				string.append(QString(" %1").arg(attrUnits));
			}
		}
	}
	return string;
}

void ProcessItemView::refreshText() {
	setText(getItemString(processItem));
}
