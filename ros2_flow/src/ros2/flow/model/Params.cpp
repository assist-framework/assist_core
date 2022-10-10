#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/BaseNode.h>

namespace ros2::flow {

BaseParameter::BaseParameter(const std::string & name, const std::string & help, BaseNode * o)
: m_name(name)
, m_help(help)
, m_owner(o) {
    m_owner->registerParam(this);
}

}
