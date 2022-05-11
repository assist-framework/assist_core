#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>

namespace ros2::flow {


void BaseObject::registerData(BaseData * d) {
    for (auto it = m_vecData.cbegin(); it != m_vecData.cend(); it++) {
        if ((*it)->getName() == d->getName()) {
            std::cerr << "Error the data " << d->getName() << " is already registered " << this->getName()<< std::endl;
            return;
        }
    }
    m_vecData.insert(d);

    if (m_context)
        m_context->notifyDataRegistered(this,d);
}

void BaseObject::unregisterData(BaseData * d) {
    if (m_vecData.find(d) == m_vecData.end()) return;

    d->disconnect();

    if (m_context)
        m_context->notifyDataUnRegistered(this,d);

    m_vecData.erase(d);
    d->setOwner(NULL);
}

}
