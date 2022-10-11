#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/BaseNode.h>
#include <ros2/flow/model/Links.h>
#include <ros2/flow/model/TaskNode.h>

namespace ros2::flow {

void BaseDataLink::notify_input() {
    m_owner->notify_link(this);
}

BaseDataLink::InitLink::InitLink(BaseDataLink * l, const std::string & name, const std::string & help, TaskNode * o)
: m_name(name),  m_help(help), m_owner(o) {
    m_owner->registerLink(l);
}

}
