#include "processview.h"
#include <QDebug>
#include <QFileDialog>


ProcessView::ProcessView(QMdiArea * parent, QFile * file, QString fileName, struct config_workspace * config): fileName(fileName), process(file), config(config), modified(false) {
	list = new QListWidget(this);
    resize(2400/devicePixelRatio(),500/devicePixelRatio());
	setWidget(list);
	setAttribute(Qt::WA_DeleteOnClose);
	parent->addSubWindow(this);
	setWindowTitle(fileName);
	list->setSelectionMode(QAbstractItemView::ExtendedSelection);
	for (size_t i=0; i<process.items.size(); i++) {
		new ProcessItemView(process.items[i], list);
	}
	connect(list, &QListWidget::itemDoubleClicked, this, &ProcessView::editItem);
	show();
}

ProcessView::~ProcessView() {
	delete list;
}

void ProcessView::closeEvent(QCloseEvent * closeEvent) {
	if (modified) {
		QMessageBox::StandardButton res = QMessageBox::warning(this, "Confirmation", "You have unsaved changes! Do you want to save or discard them?", QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel);
		switch (res) {
			case QMessageBox::Discard: closeEvent->accept(); break;
			case QMessageBox::Cancel: closeEvent->ignore(); break;
			case QMessageBox::Save: saveProcess(); break;
			default: break;
		}
	}
}

void ProcessView::keyPressEvent(QKeyEvent * ev) {
	if (ev->key() == Qt::Key_Return || ev->key() == Qt::Key_Enter) {
		QList<QListWidgetItem *> selectedItems = list->selectedItems();
		if (selectedItems.count() == 1) editItem(selectedItems[0]);
	}
}

QString ProcessView::getFileName() {
	return fileName;
}

void ProcessView::setModified(bool state) {
	modified = state;
	if (state) setWindowTitle(fileName + " (*)");
	else setWindowTitle(fileName);
}

void ProcessView::saveProcess(const QString newFileName) {
	if (newFileName == nullptr || !newFileName.compare("")) {
		saveAsProcess();
		return;
	}
	QFile * file = new QFile(newFileName);
	QMessageBox msgBox;
	if (!file->open(QIODevice::WriteOnly)) {
		msgBox.setText("Unable to open file for writing");
		msgBox.exec();
		delete file;
		return;
	}
	file->write(process.getXML().toUtf8());
	fileName = file->fileName();
	setModified(false);
	file->close();
	delete file;
}

void ProcessView::saveProcess() {
	saveProcess(fileName);
}

void ProcessView::saveAsProcess() {
	QString fileName = QFileDialog::getSaveFileName(this, "Save process file", QDir::homePath(), "XML process files (*.xml);;All Files (*)");
	saveProcess(fileName);
}

void ProcessView::newItem() {
	int row = list->currentRow();
	QList<QModelIndex> selectedItems = list->selectionModel()->selectedIndexes();
	if (row == 0 && selectedItems.count() == 0) row = list->count();
	if (row < 0) row = 0;
	QDialog dialog(this);
	QFormLayout form(&dialog);
	QComboBox * comboField = new QComboBox(&dialog);
	ProcessItem * processItem;
	ProcessItemView * processItemView;

	comboField->setInsertPolicy(QComboBox::NoInsert);
	for (auto name: ProcessItem::getNames()) comboField->addItem(name);

	form.addRow("Choose process item type", comboField);

	QDialogButtonBox buttonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal, &dialog);
	form.addRow(&buttonBox);
	connect(&buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect(&buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

	if (dialog.exec() == QDialog::Accepted) {
		processItem = new ProcessItem(comboField->currentText());
		process.items.insert(process.items.begin()+row, processItem);
		setModified(true);
		processItemView = new ProcessItemView(processItem, list, row);
		editItem(processItemView);
	}
	delete comboField;
}

void ProcessView::editItem(QListWidgetItem * listItem) {
	if (listItem == nullptr) {
		QList<QListWidgetItem *> selectedItems = list->selectedItems();
		if (selectedItems.count() == 1) listItem = selectedItems[0];
		else {
			QApplication::beep();
			return;
		}
	}
	ProcessItemView * processItemView = dynamic_cast<ProcessItemView *>(listItem);
	ProcessItem * item = processItemView->processItem;

	QDialog dialog(this);
	QFormLayout form(&dialog);

	std::vector<QComboBox *> comboFields;
	std::vector<QLineEdit *> textFields;
	for (auto attr = item->attribs.begin(); attr != item->attribs.end(); attr++) {
		QString & attrName = std::get<0>(*attr);
		QString & attrValue = std::get<1>(*attr);
		QString & attrUnits = std::get<2>(*attr);
		QString attrLabel = attrName;
		if (attrUnits.compare("")) attrLabel.append(QString(" (%2)").arg(attrUnits));
		QLineEdit * lineEdit = new QLineEdit(&dialog);
		lineEdit->setText(attrValue);
		textFields.push_back(lineEdit);
		form.addRow(attrLabel, lineEdit);
	}
	if (item->attribs.empty()) {
		const QString & itemName = item->name;
		const QString & itemValue = item->value;
		const QString & itemUnits = item->valueUnits;
		QString itemLabel = itemName;
		if (itemUnits.compare("")) itemLabel.append(QString(" (%2)").arg(itemUnits));
		if (!itemName.compare("goto")) {
			QComboBox * lineEdit = new QComboBox(&dialog);
			lineEdit->setInsertPolicy(QComboBox::NoInsert);
			for (auto i = 0; i<list->count(); i++)
				lineEdit->addItem(QString("%1").arg(i+1));
			lineEdit->setCurrentIndex(itemValue.toInt()-1);
			comboFields.push_back(lineEdit);
			form.addRow(itemLabel, lineEdit);
		} else {
			QLineEdit * lineEdit = new QLineEdit(&dialog);
			lineEdit->setText(itemValue);
			textFields.push_back(lineEdit);
			form.addRow(itemLabel, lineEdit);
		}
	}
	QDialogButtonBox buttonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, Qt::Horizontal, &dialog);
	form.addRow(&buttonBox);
	connect(&buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	connect(&buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

	if (dialog.exec() == QDialog::Accepted) {
		auto attr = item->attribs.begin();
		for (unsigned long i = 0; i < textFields.size() && attr != item->attribs.end(); i++) {
			auto field = textFields[i];
			QString & attrValue = std::get<1>(*attr);
			attrValue = field->text();
			attr++;
		}
		if (item->attribs.empty()) {
			if (comboFields.size()) item->value = comboFields[0]->currentText();
			else			item->value = textFields[0]->text();
		}
		setModified(true);
	}
	processItemView->refreshText();
	for (auto item: textFields) delete item;
	for (auto item: comboFields) delete item;

}

void ProcessView::copyItem() {
	QListWidgetItem * temp;
	QList<QModelIndex> selectedItems = list->selectionModel()->selectedIndexes();
	if (selectedItems.count() == 0) {
		QApplication::beep();
		return;
	}
	clipboard.clear();
	//vector<ProcessItemView *>().swap(clipboard); // clear with realloc
	for (auto item : selectedItems) {
		temp = list->item(item.row());
		clipboard.push_back(dynamic_cast<ProcessItemView *>(temp));
	}
}

void ProcessView::pasteItem() {
	auto destIndex = list->currentIndex().row() + 1;
	if (clipboard.size() == 0) {
		QApplication::beep();
		return;
	}
	for (auto item = clipboard.rbegin(); item != clipboard.rend(); item++) {
		ProcessItem * dupProcessItem = new ProcessItem(*(*item)->processItem);
		ProcessItemView * dupProcessItemView = new ProcessItemView(dupProcessItem, list, destIndex);
		list->insertItem(destIndex, dupProcessItemView);
		process.items.insert(process.items.begin()+destIndex, dupProcessItem);
	}
	setModified(true);
}

void ProcessView::upItem() {
	QListWidgetItem * temp;
	QList<QModelIndex> selectedItems = list->selectionModel()->selectedIndexes();
	std::vector<int> oldIndices;
	int oldIndex;
	int newIndex;
	for (auto item : selectedItems) oldIndices.push_back(item.row());
	sort(oldIndices.begin(), oldIndices.end());
	for (auto i = oldIndices.begin(); i != oldIndices.end(); i++) {
		oldIndex = (*i);
		newIndex = oldIndex - 1;
		if (oldIndex<1) {
			QApplication::beep();
			break;
		}
		temp = list->takeItem(oldIndex);
		list->insertItem(newIndex, temp);
		list->item(newIndex)->setSelected(true);
		process.items.erase(process.items.begin() + oldIndex);
		process.items.insert(process.items.begin() + newIndex, dynamic_cast<ProcessItemView *>(temp)->processItem);
	}
	setModified(true);
}

void ProcessView::downItem() {
	QListWidgetItem * temp;
	QList<QModelIndex> selectedItems = list->selectionModel()->selectedIndexes();
	std::vector<int> oldIndices;
	int oldIndex;
	int newIndex;
	for (auto item : selectedItems) oldIndices.push_back(item.row());
	sort(oldIndices.begin(), oldIndices.end());
	for (auto i = oldIndices.rbegin(); i != oldIndices.rend(); i++) {
		if ((*i) + 1 == list->count()) {
			QApplication::beep();
			break;
		}
		oldIndex = (*i);
		newIndex = oldIndex + 1;
		temp = list->takeItem(oldIndex);
		list->insertItem(newIndex, temp);
		list->item(newIndex)->setSelected(true);
		process.items.erase(process.items.begin() + oldIndex);
		process.items.insert(process.items.begin() + newIndex, dynamic_cast<ProcessItemView *>(temp)->processItem);
	}
	setModified(true);
}

void ProcessView::delItem() {
	QListWidgetItem * temp;
	QList<QModelIndex> selectedItems = list->selectionModel()->selectedIndexes();
	if (selectedItems.count() == 0) {
		QApplication::beep();
		return;
	}
	std::vector<int> oldIndices;
	for (auto item : selectedItems) oldIndices.push_back(item.row());
	sort(oldIndices.begin(), oldIndices.end());
	for (auto i = oldIndices.rbegin(); i != oldIndices.rend(); i++) {
		temp = list->takeItem((*i));
		delete dynamic_cast<ProcessItemView *>(temp)->processItem;
		process.items.erase(process.items.begin()+(*i));
		delete temp;
	}
	setModified(true);
}
