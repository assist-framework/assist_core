#pragma once

#include <memory>
#include <ros2/flow/BaseObject.h>


namespace ros2::flow {

class Context {
public:
    class MutationListener {
    public:

        virtual void notifyObjectCreated(flow::BaseObject * o) = 0;

    };

    friend class BaseObject;
    friend class BaseData;

    typedef std::shared_ptr<Context> SPtr;

    static Context * getRootContext();

    static void setRootContext(Context * c);

    flow::BaseObject::SPtr getSPtr(flow::BaseObject * o) {
        for (auto it=m_objects.begin();it!=m_objects.end();it++) {
            if ((*it).get() == o) {
                return (*it);
            }
        }
        return NULL;
    }

//    BaseObject * getObject(std::string name) {
//        for (auto it=m_objects.begin();it!=m_objects.end();it++) {
//            if ((*it)->getName() == name) return (*it).get();
//        }
//        return NULL;
//    }

//    flow::BaseObject * createObject(flow::BaseObjectDescription * arg) {
//        flow::BaseObject::SPtr obj = flow::ObjectFactory::getInstance()->createObject(arg);
//        if (obj == NULL) return NULL;

//        m_objects.insert(obj);

////        obj->setContext(this);
////        obj->init();

//        notifyObjectCreated(obj.get());

//        return obj.get();
//    }

//    void deleteObject(flow::BaseObject * o) {
//        for (auto it=m_objects.begin();it!=m_objects.end();it++) {
//            if ((*it).get() == o) {
//                m_objects.erase(it);
//                return;
//            }
//        }
//    }

//    void clear() {
//        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
//            deleteObject((*it).get());
//        }
//    }

    void addListener(MutationListener * l) {
        m_listeners.insert(l);
    }

    void removeListener(MutationListener * l) {
        m_listeners.erase(l);
    }

    std::set<flow::BaseObject::SPtr> & getObjects() { return m_objects; }

private:
    std::set<flow::BaseObject::SPtr> m_objects;
    std::set<MutationListener *> m_listeners;

    void notifyObjectCreated(flow::BaseObject * o) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++)
            (*it)->notifyObjectCreated(o);
    }

};

}
