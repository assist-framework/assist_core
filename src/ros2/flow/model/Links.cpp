#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/Links.h>
#include <ros2/flow/model/TaskNode.h>

namespace ros2::flow {

void BaseDataLinkIn::notify_data_change() {
    notify_task();
}

void BaseDataLinkIn::notify_task() {
	if(m_owner && hasOption(LinkOption::NO_CALLBACK)) return;
    m_owner->notify_link(this);
}

void BaseDataLinkInOut::notify_task() {
	if(m_owner && hasOption(LinkOption::NO_CALLBACK)) return;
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
