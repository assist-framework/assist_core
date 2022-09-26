#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

BaseObject::~BaseObject() {
    auto toDelete = m_vecData;
    for (auto it = toDelete.cbegin(); it != toDelete.cend(); it++) {
        unregisterData(*it);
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
}

void BaseObject::unregisterData(BaseData * d) {
    auto it = m_vecData.find(d);
    if (it == m_vecData.end()) return;

    m_vecData.erase(d);

    d->setOwner(NULL);
}


//static void destroyPlugin(void) __attribute__((destructor));
//static void destroyPlugin(void) {
//    std::cout << "DESTROY " << std::endl;
//}

}
