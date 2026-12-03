#include "vacuumcomponentlabel.h"

VacuumComponentLabel::VacuumComponentLabel(QWidget * parent, struct client_workspace * c_ws): QLabel(parent), c_ws(c_ws) {

}

void VacuumComponentLabel::setCallback(bool (*func)(struct client_workspace *, void *), void * param) {
	callbackFunc = func;
	callbackParam = param;
}

bool VacuumComponentLabel::outside(QMouseEvent * event) {
	return event->pos().x() < 0 ||
	       event->pos().x() > rect().width() ||
	       event->pos().y() < 0 ||
	       event->pos().y() > rect().height();
}

void VacuumComponentLabel::mouseReleaseEvent(QMouseEvent * event) {
	if (!outside(event) && callbackFunc != nullptr) callbackFunc(c_ws, callbackParam);
}
