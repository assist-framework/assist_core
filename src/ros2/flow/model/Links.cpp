#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/Links.h>
#include <ros2/flow/model/TaskNode.h>

namespace ros2::flow {

void BaseDataLink::notify_input() {
    m_owner->notify_link(this);
}

void BaseDataLink::InitLink::registerInputLink(BaseDataLinkIn * l) const {
    m_owner->registerInputLink(l);
}

void BaseDataLink::InitLink::registerOutputLink(BaseDataLinkOut * l) const {
    m_owner->registerOutputLink(l);
}

}
