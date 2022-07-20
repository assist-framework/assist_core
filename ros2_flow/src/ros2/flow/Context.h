#pragma once

#include <ros2/flow/BaseObject.h>

namespace ros2::flow {

class MultationListener {
public:

    virtual void notifyObjectCreated(flow::BaseObject::SPtr ) = 0;

    virtual void notifyObjectDeleted(flow::BaseObject * ) = 0;

    virtual void notifyDataRegistered(flow::BaseObject * , flow::BaseData * ) = 0;

    virtual void notifyDataUnRegistered(flow::BaseObject * ,flow::BaseData * ) = 0;

    virtual void notifyDataConnected(BaseData *, BaseData * ) = 0;

    virtual void notifyDataDisconnected(BaseData *, BaseData * ) = 0;

    virtual void notifyPluginLoaded(std::string plugin) = 0;

    virtual void notifySceneChanged(std::string scene) = 0;
};

class Context {
public:
    typedef std::shared_ptr<Context> SPtr;

    static Context::SPtr & getRootContext() {
        static Context::SPtr rootCtx = NULL;
        if (rootCtx == NULL) rootCtx = std::shared_ptr<Context>(new Context());
        return rootCtx;
    }

    void addObject(BaseObject::SPtr obj) {
        m_objects.insert(obj);
        notifyObjectCreated(obj);
    }

    void delObject(BaseObject * obj) {
        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
            if ((*it).get() == obj) {
                notifyObjectDeleted(obj);
                m_objects.erase(it);
                return;
            }
        }
    }

    BaseObject::SPtr findObject(std::string name) {
        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
            if ((*it)->getName() == name) {
                return (*it);
            }
        }
        return NULL;
    }

    void clear() {
        for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
            notifyObjectDeleted((*it).get());
        }
        m_objects.clear();
    }

    const std::set<BaseObject::SPtr> & getObjects() const { return m_objects; }

    void notifyObjectCreated(flow::BaseObject::SPtr obj) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyObjectCreated(obj);
        }
    }

    void notifyObjectDeleted(flow::BaseObject * obj) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyObjectDeleted(obj);
        }
    }

    void notifyDataRegistered(flow::BaseObject * obj, flow::BaseData * d) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyDataRegistered(obj,d);
        }
    }

    void notifyDataUnRegistered(flow::BaseObject * obj,flow::BaseData * d) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyDataUnRegistered(obj,d);
        }
    }

    void notifyDataConnected(flow::BaseData * src,flow::BaseData * dst) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyDataConnected(src,dst);
        }
    }

    void notifyDataDisconnected(flow::BaseData * src,flow::BaseData * dst) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyDataDisconnected(src,dst);
        }
    }

    void notifyPluginLoaded(std::string plugin) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifyPluginLoaded(plugin);
        }
    }

    void notifySceneChanged(std::string scene) {
        for (auto it=m_listeners.cbegin();it!=m_listeners.cend();it++) {
            (*it)->notifySceneChanged(scene);
        }
    }

    void addListener(MultationListener * l) {
        m_listeners.insert(l);
    }

    void delListener(MultationListener * l) {
        m_listeners.erase(l);
    }

private:
    Context() {}

    std::set<BaseObject::SPtr> m_objects;
    std::set<MultationListener *> m_listeners;
};

}
