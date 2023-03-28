#include <assist/core/model/Base.h>
#include <assist/core/model/Links.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core {

void BaseDataLinkIn::notify_data_change() {
    notify_task();
}

void BaseDataLinkIn::notify_task() {

	if(hasOption(LinkOption::NO_CALLBACK)) return;
    m_owner->notify_link(this);
	endEdit();
}


void BaseDataLinkInOut::notify_task() {
	if(hasOption(LinkOption::NO_CALLBACK)) return;
	m_owner->notify_link(this);
}

void BaseDataLink::InitLink::registerInputLink(BaseDataLinkIn * l) const {
    m_owner->registerInputLink(l);
}

void BaseDataLink::InitLink::registerOutputLink(BaseDataLinkOut * l) const {
    m_owner->registerOutputLink(l);
}

void BaseDataLink::InitLink::registerInOutputLink(BaseDataLinkInOut * l) const {
    m_owner->registerInOutputLink(l);
}


}
