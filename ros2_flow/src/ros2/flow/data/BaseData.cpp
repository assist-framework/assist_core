#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>
#include <string>
#include <sstream>

namespace ros2::flow {

BaseData::BaseData(const std::string & name, const std::string & help, BaseObject * o)
: m_owner(o)
, m_name(name)
, m_help(help)
, m_option(DataOption::INOUT) {
    o->registerData(this);
}

BaseData::~BaseData() {
    disconnect();
    setOwner(NULL);
}

std::string BaseData::getPath() const {
    return getOwner()->getPathName() + "." + this->getName();
}

void BaseData::notify_connect(ros2::flow::BaseData * d) {
    if (m_owner==NULL) return;
//    if (m_owner->getContext()==NULL) return;

//    m_owner->getContext()->notifyConnected(this,d);
    Context::getRootContext()->notifyConnected(this,d);
}

void BaseData::notify_disconnect(ros2::flow::BaseData * d) {
    if (m_owner==NULL) return;
//    if (m_owner->getContext()==NULL) return;

//    m_owner->getContext()
    Context::getRootContext()->notifyDisconnected(this,d);
}

void BaseData::setOwner(BaseObject * owner) {
    if (m_owner == owner) return;

    if (m_owner) m_owner->unregisterData(this);
    m_owner=owner;
    if (owner != NULL) owner->registerData(this);
}

}
