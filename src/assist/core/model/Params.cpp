#include <assist/core/model/Base.h>

namespace assist::core {

BaseParameter::BaseParameter(const std::string & name, const std::string & help, ParametricObject * o)
: m_name(name)
, m_help(help)
, m_owner(o) {
    m_owner->registerParam(this);
}

}
