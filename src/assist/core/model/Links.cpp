#include <assist/core/model/Base.h>
#include <assist/core/model/Links.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core {

BaseDataLinkIn::~BaseDataLinkIn() {
    m_owner->unregisterInputLink(this);
}

BaseDataLinkOut::~BaseDataLinkOut() {
    m_owner->unregisterOutputLink(this);
}


void BaseDataLinkIn::notify_data_change() {
    m_callback();
}

void BaseDataLinkIn::notify_task() {
//	if(hasOption(LinkOption::NO_CALLBACK)) return;
    m_owner->notify_link(this);
}


void BaseDataLinkInOut::notify_task() {
//	if(hasOption(LinkOption::NO_CALLBACK)) return;
	m_owner->notify_link(this);
    endEdit();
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
