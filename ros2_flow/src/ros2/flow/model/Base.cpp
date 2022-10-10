#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/BaseNode.h>

namespace ros2::flow {

void BaseDataLink::notify_input() {
    m_owner->notify_link(this);
}

BaseParameter::InitParams::InitParams(BaseParameter * p, const std::string & name, const std::string & help, BaseNode * o)
: m_name(name),  m_help(help), m_owner(o) {
    m_owner->registerParam(p);
}

BaseDataLink::InitLink::InitLink(BaseDataLink * l, const std::string & name, const std::string & help, BaseNode * o)
: m_name(name),  m_help(help), m_owner(o) {
    m_owner->registerLink(l);
}

}
