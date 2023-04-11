#include <assist/core/model/Base.h>
#include <assist/core/model/links/DataLinks.h>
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


}
