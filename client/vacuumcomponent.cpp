#include "vacuumcomponent.h"
#include "grid.h"

VacuumComponent::VacuumComponent(): QWidget() {}
VacuumComponent::VacuumComponent(const VacuumComponent &): QWidget() {}

VacuumComponent::VacuumComponent(QWidget * parent, struct client_workspace * c_ws, const QString & file, bool (*callback_func)(struct client_workspace *, char, void *), void * callback_param):
        QWidget(parent), parent(parent), c_ws(c_ws), state(state_off), isPressed(false), stateOn(file+"_on.svg", this), stateOffing(file+"_offing.svg", this), stateOning(file+"_offing.svg", this), stateOff(file+"_off.svg", this), stateUndef(file+"_pressed.svg", this), filename(file), callbackFunc(callback_func), callbackParam(callback_param), labels(0) {
	QSize commonSize = QSize(1*grid.x(), 1*grid.y());
	stateOn.setFixedSize(commonSize);
	stateOffing.setFixedSize(commonSize);
	stateOff.setFixedSize(commonSize);
	stateOning.setFixedSize(commonSize);
	stateUndef.setFixedSize(commonSize);
	stateOff.raise();
	setFixedSize(commonSize);
}

VacuumComponent::VacuumComponent(QWidget * parent,struct client_workspace * c_ws,  int width, int height, const QString & onColor, const QString & offingColor, const QString & oningColor, const QString & offColor, const QString & pressedColor, bool (*callback_func)(struct client_workspace *, char, void *), void * callback_param):
        QWidget(parent), parent(parent), c_ws(c_ws), state(state_off), isPressed(false), stateOn(this), stateOffing(this), stateOning(this), stateOff(this), stateUndef(this), onColor(onColor), offingColor(offingColor), oningColor(oningColor), offColor(offColor), undefColor(pressedColor), callbackFunc(callback_func), callbackParam(callback_param), labels(0) {
	stateOn.setStyleSheet(style.arg(onColor));
	stateOn.setGeometry(0, 0, width, height);
	stateOn.setStyleSheet(style.arg(onColor));
	stateOn.setGeometry(0, 0, width, height);
	stateOffing.setStyleSheet(style.arg(offingColor));
	stateOffing.setGeometry(0, 0, width, height);
	stateOffing.setStyleSheet(style.arg(offingColor));
	stateOffing.setGeometry(0, 0, width, height);
	stateOning.setStyleSheet(style.arg(oningColor));
	stateOning.setGeometry(0, 0, width, height);
	stateOning.setStyleSheet(style.arg(oningColor));
	stateOning.setGeometry(0, 0, width, height);
	stateOff.setStyleSheet(style.arg(offColor));
	stateOff.setGeometry(0, 0, width, height);
	stateOff.setStyleSheet(style.arg(offColor));
	stateOff.setGeometry(0, 0, width, height);
	stateUndef.setStyleSheet(style.arg(pressedColor));
	stateUndef.setGeometry(0, 0, width, height);
	stateOff.raise();
	setFixedSize(QSize(width, height));
}

VacuumComponent::~VacuumComponent() {
	for (size_t i=0; i<labels.size(); i++) {
		delete labels[i];
	}
};

void VacuumComponent::setPressed(bool pressed) {
	isPressed = pressed;
	if (isPressed) setIcon(state_undef);
	else setIcon(state);
}

void VacuumComponent::setState(component_states s) {
	if (isPressed) return;
	state = s;
	setIcon(state);
}

void VacuumComponent::setState(int8_t closed) {
	switch (closed) {
		case 0:  setState(state_on);     break;
		case 1:  setState(state_offing); break;
		case 2:  setState(state_oning);  break;
		case 3:  setState(state_off);    break;
		default: setState(state_undef);  break;
	}
}

component_states VacuumComponent::getState() {
	return state;
}

void VacuumComponent::setIcon(component_states s) {
	switch (s) {
	case state_on:     QMetaObject::invokeMethod(&stateOn, "raise", Qt::QueuedConnection);     break;
	case state_offing: QMetaObject::invokeMethod(&stateOffing, "raise", Qt::QueuedConnection); break;
	case state_oning:  QMetaObject::invokeMethod(&stateOning, "raise", Qt::QueuedConnection);  break;
	case state_off:    QMetaObject::invokeMethod(&stateOff, "raise", Qt::QueuedConnection);    break;
	default:           QMetaObject::invokeMethod(&stateUndef, "raise", Qt::QueuedConnection);  break;
	}
}

int VacuumComponent::addLabel(const QString & text, bool (*callbackFunc)(struct client_workspace *, void *), void * callbackParam) {
	labels.push_back(new VacuumComponentLabel(parent, c_ws));
	labels.back()->setText(text);
	//labels.back()->setFont(QFont("Helvetica", 15));
	setLabelColor(labels.size()-1, "black");
	labels.back()->setCallback(callbackFunc, callbackParam);
	return labels.size()-1;
}

int VacuumComponent::addLabel(const QString & text, bool (*callbackFunc)(struct client_workspace *, void *)) {
	return addLabel(text, callbackFunc, (void *) this);
}

int VacuumComponent::addLabel(const QString & text) {
	return addLabel(text, nullptr, nullptr);
}

/*
void VacuumComponent::setLabelFontSize(int labelNumber, int size) {
	labels[labelNumber]->setFont(QFont("Helvetica", size));
}
*/

void VacuumComponent::setLabelGeometry(int labelNumber, int x, int y, int width, int height, Qt::Alignment align) {
	const QPoint labelpos = this->mapToParent(rect().center()) + QPoint(x, y);
	x = labelpos.x();
	y = labelpos.y();
	if (align & Qt::AlignLeft)	x = labelpos.x();
	if (align & Qt::AlignRight)	x = labelpos.x() - width;
	if (align & Qt::AlignHCenter)	x = labelpos.x() - width/2;
	if (align & Qt::AlignTop)	y = labelpos.y();
	if (align & Qt::AlignBottom)	y = labelpos.y() - height;
	if (align & Qt::AlignVCenter)	y = labelpos.y() - height/2;
	labels[labelNumber]->setGeometry(x, y, width, height);
	setLabelAlignment(labelNumber, align);
}

void VacuumComponent::setLabelAlignment(int labelNumber, Qt::Alignment align) {
	labels[labelNumber]->setAlignment(align);
}

void VacuumComponent::setLabelColor(int labelNumber, const QString & color) {
	QMetaObject::invokeMethod(labels[labelNumber], "setStyleSheet", Qt::QueuedConnection, Q_ARG(QString, labelStyle.arg(color)));
}

void VacuumComponent::setLabelText(int labelNumber, const QString text) {
	if (isPressed) return;
	QMetaObject::invokeMethod(labels[labelNumber], "setText", Qt::QueuedConnection, Q_ARG(QString, text));
}

void * VacuumComponent::getCallbackParam() {
	return callbackParam;
}

QPoint VacuumComponent::center() {
	return this->mapToGlobal(rect().center());
}

bool VacuumComponent::outside(QMouseEvent * event) {
	return event->pos().x() < 0 ||
	       event->pos().x() > rect().width() ||
	       event->pos().y() < 0 ||
	       event->pos().y() > rect().height();
}

void VacuumComponent::mousePressEvent(QMouseEvent * event) {
	//qDebug("mousePressEvent");
	if (event->button() == Qt::LeftButton) {
		setPressed(true);
	}
}

void VacuumComponent::mouseReleaseEvent(QMouseEvent * event) {
	qDebug("mouseReleaseEvent");
	component_states new_state;
	if (event->button() == Qt::LeftButton && !outside(event)) {
		if (callbackFunc == nullptr) return;
		setPressed(false);
		if (state == state_off)         new_state = state_on;
		else if (state == state_on)     new_state = state_off;
		else if (state == state_oning)  new_state = state_off;
		else if (state == state_offing) new_state = state_on;
		else return;
		qDebug() << "calling callback " << new_state;
		if (!callbackFunc(c_ws, new_state, callbackParam)) {
			qDebug() << "error in callback";
		}
	}
}

void VacuumComponent::mouseMoveEvent(QMouseEvent * event) {
	//qDebug() << "mouseMoveEvent" << outside(event);
	setPressed(!outside(event));
}
