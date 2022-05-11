#pragma once

#include <memory>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

class BaseContext {
public:

    static BaseContext * getRootContext();

    static void setRootContext(BaseContext * c);

    BaseObject * getObject(std::string name) {
        for (auto it=m_objects.begin();it!=m_objects.end();it++) {
            if ((*it)->getName() == name) return (*it).get();
        }
        return NULL;
    }

    flow::BaseObject * createObject(flow::BaseObjectDescription * arg) {
        flow::BaseObject::SPtr obj = flow::ObjectFactory::getInstance()->createObject(arg);
        if (obj == NULL) return NULL;

        obj->setContext(this);
        obj->init();

        m_objects.insert(obj);

        notifyObjectCreated(obj);

        return obj.get();
    }

    void deleteObject(flow::BaseObject * o) {
        for (auto it=m_objects.begin();it!=m_objects.end();it++) {
            if ((*it).get() == o) {
                flow::BaseObject::SPtr obj = (*it);

                for (auto dataIt=obj->getDataFields().begin();dataIt!=obj->getDataFields().end();dataIt++) {
                    (*dataIt)->disconnect();
                    obj->unregisterData(*dataIt);
                }

                notifyObjectDeleted(o);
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

    virtual void notifyObjectCreated(flow::BaseObject::SPtr ) = 0;

    virtual void notifyObjectDeleted(flow::BaseObject * ) = 0;

    virtual void notifyDataRegistered(flow::BaseObject * ,flow::BaseData * ) = 0;

    virtual void notifyDataUnRegistered(flow::BaseObject * ,flow::BaseData * ) = 0;

    virtual void notifyConnected(flow::BaseData * ,flow::BaseData * ) = 0;

    virtual void notifyDisconnected(flow::BaseData * ,flow::BaseData * ) = 0;

private:
    std::set<flow::BaseObject::SPtr> m_objects;
};

}
