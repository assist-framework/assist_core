#pragma once

#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/BaseNode.h>

namespace ros2::flow {

class Context {
public:
    static Context * getRootContext();

    void addObject(BaseNode * obj) {
        m_objects.insert(obj);
    }

    void delObject(BaseNode * obj) {
        auto it = m_objects.find(obj);

        if (it == m_objects.cend())
            return;

        m_objects.erase(it);

        delete obj;
        std::cout << "END DELETE " << std::endl;
    }

    BaseNode * findObject(std::string name) {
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

    const std::set<BaseNode *> & getObjects() const { return m_objects; }

private:
    Context() {}

    std::set<BaseNode *> m_objects;
};

}
