#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/BaseObject.h>
#include <string>
#include <sstream>
#include <ros2/flow/Context.h>

namespace ros2::flow {

BaseData::BaseData(const std::string & name, const std::string & help, BaseObject * o)
: m_owner(o)
, m_name(name)
, m_help(help)
, m_option(DataOption::INOUT)
, m_edited(false) {
    if (m_owner!=NULL)
        o->registerData(this);
}

BaseData::~BaseData() {
    std::vector<Listeners> listeners = m_listeners;
    for (auto it=listeners.cbegin();it!=listeners.cend();it++) {
        it->m_listener->notify_deleteData(this);
    }

    for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++) {
        (*it)->m_outputs.erase(this);
        notify_disconnect(*it);
    }

    for (auto it=m_outputs.cbegin();it!=m_outputs.cend();it++) {
        (*it)->m_inputs.erase(this);
        notify_disconnect(*it);
    }

    //it will unregister the data (and delete widgets)
    setOwner(NULL);
}

std::string BaseData::getPath() const {
    return getOwner()->getPathName() + "." + this->getName();
}

void BaseData::setOwner(BaseObject * owner) {
    if (m_owner == owner) return;

    if (m_owner) m_owner->unregisterData(this);
    m_owner=owner;
    if (owner != NULL) owner->registerData(this);
}

void BaseData::notify_connect(ros2::flow::BaseData * d) {
    Context::getRootContext()->notifyDataConnected(this,d);
}

void BaseData::notify_disconnect(ros2::flow::BaseData * d) {
    Context::getRootContext()->notifyDataDisconnected(this,d);
}

}
