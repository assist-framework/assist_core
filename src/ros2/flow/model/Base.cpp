#include <ros2/flow/model/Base.h>

namespace ros2::flow {

BaseParameter::InitParams::InitParams(BaseParameter * p, const std::string & name, const std::string & help, ParametricObject * o)
: m_name(name),  m_help(help), m_owner(o) {
    m_owner->registerParam(p);
}

}
