#include <ros2/flow/BaseData.h>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>
#include <string>
#include <sstream>

namespace ros2::flow {

BaseData::BaseData(const std::string & name, const std::string & help, BaseObject * o)
: m_object(o)
, m_name(name)
, m_help(help) {
    o->registerData(this);
}

BaseData::~BaseData() {
    if (m_object)
        m_object->unregisterData(this);
}

std::string BaseData::ownerPathName(const BaseData * link) const {
    return link->getOwner()->getPathName();
}

void BaseData::notify_connect(ros2::flow::BaseData * d) {
    if (m_object==NULL) return;
    if (m_object->getContext()==NULL) return;

    m_object->getContext()->notifyConnected(this,d);
}

void BaseData::notify_disconnect(ros2::flow::BaseData * d) {
    if (m_object==NULL) return;
    if (m_object->getContext()==NULL) return;

    m_object->getContext()->notifyDisconnected(this,d);
}


}
