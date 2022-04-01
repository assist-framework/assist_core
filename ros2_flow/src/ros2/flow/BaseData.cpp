#include <ros2/flow/BaseData.h>
#include <ros2/flow/BaseObject.h>
#include <string>
#include <sstream>

namespace ros2::flow {

BaseData::BaseData(const std::string & name, const std::string & help, BaseObject * o)
: m_name(name)
, m_help(help)
, m_object(o) {
    m_option = DataOption::INOUT;
    o->registerData(this);
}

BaseData::~BaseData() {
    m_object->unregisterData(this);
}

BaseObject * BaseData::getOwner() const {
    return m_object;
}

std::string BaseData::baseLinkPath(BaseData * link) {
    if (link==NULL) return "";
    return std::string("@") + link->getOwner()->getName() + "." + link->getName();
}


}
