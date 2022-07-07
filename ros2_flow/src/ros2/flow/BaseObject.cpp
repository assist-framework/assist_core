#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>

namespace ros2::flow {


BaseObject::~BaseObject() {
    auto toDelete = m_vecData;
    for (auto it = toDelete.cbegin(); it != toDelete.cend(); it++) {
        (*it)->disconnect();
        unregisterData(*it);
    }

    if (m_context)
        m_context->notifyObjectDeleted(this);
}

void BaseObject::setContext(Context * c) {
    m_context = c;
    m_context->notifyObjectCreated(this);
}

void BaseObject::registerData(BaseData * d) {
    if (m_vecData.find(d) != m_vecData.end()) return;

    for (auto it = m_vecData.cbegin(); it != m_vecData.cend(); it++) {
        if ((*it)->getName() == d->getName()) {
            std::cerr << "Error the data " << d->getName() << " is already registered in " << this->getName()<< std::endl;
            return;
        }
    }

    m_vecData.insert(d);
    d->setOwner(this);

    if (m_context)
        m_context->notifyDataRegistered(this,d);
}

void BaseObject::unregisterData(BaseData * d) {
    auto it = m_vecData.find(d);
    if (it == m_vecData.end()) return;

    if (m_context)
        m_context->notifyDataUnRegistered(this,d);

    m_vecData.erase(d);

    d->setOwner(NULL);
}

BaseObject::SPtr BaseObject::toSPtr() {
    if (m_context==NULL) return NULL;
    return m_context->getSPtr(this);
}

}
