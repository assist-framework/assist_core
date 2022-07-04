#pragma once

#include <memory>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

class Context {
public:
    class MutationListener {
    public:

        virtual void notifyObjectCreated(flow::BaseObject * o) = 0;

        virtual void notifyObjectDeleted(flow::BaseObject * ) = 0;

        virtual void notifyDataRegistered(flow::BaseObject * ,flow::BaseData * ) = 0;

        virtual void notifyDataUnRegistered(flow::BaseObject * ,flow::BaseData * ) = 0;

        virtual void notifyConnected(flow::BaseData * ,flow::BaseData * ) = 0;

        virtual void notifyDisconnected(flow::BaseData * ,flow::BaseData * ) = 0;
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

    static bool loadXML(const std::string & fn,Context::SPtr & ctx);
    
    static bool saveXML(const std::string & fn,Context::SPtr & ctx);

    void addListener(MutationListener * l) {
        m_listeners.insert(l);

        //synchronize the listener with the model
        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
            l->notifyObjectCreated((*it).get());            
        }

//        //synchronize data
//        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
//            for (auto itd=(*it)->getDataFields().cbegin();itd!=(*it)->getDataFields().cend();itd++) {
//                l->notifyDataRegistered((*it).get(),(*itd));
//            }
//        }

        //synchronize connections
        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
            for (auto itd=(*it)->getDataFields().cbegin();itd!=(*it)->getDataFields().cend();itd++) {
                if (flow::BaseData * d_src = dynamic_cast<flow::BaseData*>(*itd)) {
                    for (auto itc=d_src->getInputs().cbegin();itc!=d_src->getInputs().cend();itc++) {
                        if (flow::BaseData * d_dst = dynamic_cast<flow::BaseData*>(*itc))
                            l->notifyConnected(d_src,d_dst);
                    }

                    for (auto itc=d_src->getOutputs().cbegin();itc!=d_src->getOutputs().cend();itc++) {
                        if (flow::BaseData * d_dst = dynamic_cast<flow::BaseData*>(*itc))
                            l->notifyConnected(d_dst,d_src);
                    }
                }
            }
        }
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

    void notifyObjectDeleted(flow::BaseObject * o) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++)
            (*it)->notifyObjectDeleted(o);
    }

    void notifyDataRegistered(flow::BaseObject * o,flow::BaseData * d) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++)
            (*it)->notifyDataRegistered(o,d);
    }

    void notifyDataUnRegistered(flow::BaseObject * o,flow::BaseData * d) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++)
            (*it)->notifyDataUnRegistered(o,d);
    }

    void notifyConnected(flow::BaseData * d1,flow::BaseData * d2) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++)
            (*it)->notifyConnected(d1,d2);
    }

    void notifyDisconnected(flow::BaseData * d1,flow::BaseData * d2) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++)
            (*it)->notifyDisconnected(d1,d2);
    }
};

}
