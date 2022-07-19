#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>

namespace ros2::flow {


BaseObject::~BaseObject() {
    auto toDelete = m_vecData;
    for (auto it = toDelete.cbegin(); it != toDelete.cend(); it++) {
        unregisterData(*it);
    }

//    Context::getRootContext()->notifyObjectDeleted(this);

    for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
        (*it)->notifyDelete();
    }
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

    std::cout << "SZ LIST = " << m_listeners.size() << std::endl;

    for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
        std::cout << "POPO" << std::endl;
        (*it)->notifyDataRegistered(d);
    }
}

void BaseObject::unregisterData(BaseData * d) {
    auto it = m_vecData.find(d);
    if (it == m_vecData.end()) return;

    for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
        (*it)->notifyDataUnRegistered(d);
    }

    m_vecData.erase(d);

    d->setOwner(NULL);
}

}
