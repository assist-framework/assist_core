#pragma once

#include <memory>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

class BaseContext {
public:
    typedef std::shared_ptr<BaseContext> SPtr;

    static BaseContext * getRootContext();

    static void setRootContext(BaseContext * c);

    flow::BaseObject::SPtr getSPtr(flow::BaseObject * o) {
        for (auto it=m_objects.begin();it!=m_objects.end();it++) {
            if ((*it).get() == o) {
                return (*it);
            }
        }
        return NULL;
    }

    BaseObject * getObject(std::string name) {
        for (auto it=m_objects.begin();it!=m_objects.end();it++) {
            if ((*it)->getName() == name) return (*it).get();
        }
        return NULL;
    }

    flow::BaseObject * createObject(flow::BaseObjectDescription * arg) {
        flow::BaseObject::SPtr obj = flow::ObjectFactory::getInstance()->createObject(arg);
        if (obj == NULL) return NULL;

        m_objects.insert(obj);

        obj->setContext(this);
        obj->init();

        return obj.get();
    }

    void deleteObject(flow::BaseObject * o) {
        for (auto it=m_objects.begin();it!=m_objects.end();it++) {
            if ((*it).get() == o) {
                m_objects.erase(it);
                return;
            }
        }
    }

    void clear() {
        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
            deleteObject((*it).get());
        }
    }

    static BaseContext::SPtr loadXML(const std::string & fn);
    
    virtual void notifyObjectCreated(flow::BaseObject * ) {}

    virtual void notifyObjectDeleted(flow::BaseObject * ) {}

    virtual void notifyDataRegistered(flow::BaseObject * ,flow::BaseData * ) {}

    virtual void notifyDataUnRegistered(flow::BaseObject * ,flow::BaseData * ) {}

    virtual void notifyConnected(flow::BaseData * ,flow::BaseData * ) {}

    virtual void notifyDisconnected(flow::BaseData * ,flow::BaseData * ) {}

private:
    std::set<flow::BaseObject::SPtr> m_objects;
};

}
