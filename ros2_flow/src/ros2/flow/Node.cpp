#pragma once

#include <ros2/flow/Node.h>

namespace ros2::flow {

BaseParameter::BaseParameter(const std::string & name, const std::string & help, Node * o)
: m_name(name)
, m_help(help)
, m_owner(o) {
    m_owner->registerParam(this);
}

}
