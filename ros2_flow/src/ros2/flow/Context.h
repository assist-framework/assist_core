#pragma once

#include <ros2/flow/BaseObject.h>
#include <thread>

namespace ros2::flow {

class Context {
public:
    static Context * getRootContext();

    void addObject(BaseObject * obj) {
        m_objects.insert(obj);
    }

    void delObject(BaseObject * obj) {
        if (m_objects.find(obj) == m_objects.cend()) return;

        m_objects.erase(obj);
        delete obj;
    }

    BaseObject * findObject(std::string name) {
        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it);
            }
        }
        return NULL;
    }

    void clear() {
        m_objects.clear();
    }

    const std::set<BaseObject *> & getObjects() const { return m_objects; }

private:
    Context() {}

    std::set<BaseObject *> m_objects;
};

}
