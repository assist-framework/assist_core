#pragma once

#include <set>
#include <map>
#include <string>
#include <list>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>
#include <assist/core/helper/XmlLoader.h>

namespace assist::core {

//Forward declarations

class InternalDataContainer;
class ParametricContainer;
class BaseLink;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class SignalIn;
class BaseSignalOut;
class BaseDataContainer;
class BaseDataListInput;
class BaseConnectable;
class BaseDataContainer;
class BaseParameter;
class LocalTask;
class TaskEvent;

template<class T>
class Params;

class Base {
public:
    virtual const std::type_info& getTypeInfo() const = 0;

    Base * toBase() { return this; }
};

class InternalDataOwner : public virtual Base {
public:

    virtual InternalDataContainer & internalData() = 0;

};

class NamedObject {
public:
    virtual const std::string & getName() const = 0;

};

class BaseLinkContainer : public virtual NamedObject {
    friend class BaseDataContainer;

public:

    virtual size_t getId() const = 0;

    virtual void registerInputLink(BaseDataLinkIn* l) = 0;

    virtual void registerOutputLink(BaseDataLinkOut* l) = 0;

    virtual void registerInOutputLink(BaseDataLinkInOut* l) = 0;

    virtual void registerInputSignal(SignalIn* l) = 0;

    virtual void registerListInput(BaseDataListInput* l) = 0;

    virtual void unregisterInputLink(BaseDataLinkIn* l) = 0;

    virtual void unregisterOutputLink(BaseDataLinkOut* l) = 0;

    virtual void unregisterInOutputLink(BaseDataLinkInOut* l) = 0;

    virtual void unregisterInputSignal(SignalIn * l) = 0;

    virtual void unregisterListInput(BaseDataListInput* l) = 0;

    virtual void notify_connection(BaseConnectable *) = 0;

    virtual void notify_disconnection(BaseConnectable *) = 0;

protected:
    void setLinkOwner(BaseLink * l);

    static void ReleaseLinkDestroy(BaseLink* l);
};

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class ParametricContainer {
    friend class BaseParameter;
private:
    std::vector<std::shared_ptr<BaseParameter>> m_setParams;//must be declared first because it is used in the constructor of data

public:
    virtual ~ParametricContainer() {}

    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * , const T & v, const char * name, const char * help) {
        return typename Params<T>::InitParams(v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParamsValue initParams(Params<T> * , const char * name, const char * help) {
        return typename Params<T>::InitParamsValue(name,help,this);
    }

    inline const std::vector<std::shared_ptr<BaseParameter> > & getParams() const {
        return m_setParams;
    }

    inline void registerParam(BaseParameter * p) {
        for (auto it=m_setParams.cbegin();it!=m_setParams.cend();it++) {
            if ((*it).get() == p) return;
        }

        m_setParams.push_back(std::shared_ptr<BaseParameter>(p,ReleaseParamDestroy));
    }

    inline void unregisterParam(BaseParameter * p) {
        for (auto it=m_setParams.cbegin();it!=m_setParams.cend();it++) {
            if ((*it).get() == p) {
                m_setParams.erase(it);
                return;
            }
        }
    }

    virtual std::weak_ptr<BaseParameter> getParam(const std::string & name) {
        return getObjectFromName(name,m_setParams);
    }

private:
    static void ReleaseParamDestroy(BaseParameter* p);

protected:
    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::vector<std::shared_ptr<T> > & ctx) const {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }
};

class ParametricObject : public ParametricContainer {
    friend class ObjectFactory;
public:

    typedef std::shared_ptr<ParametricObject> SPtr;
    typedef std::weak_ptr<ParametricObject> WPtr;

    ParametricObject() {}

    virtual ~ParametricObject() {}

    virtual void setAttribute(const std::string & name, const std::string & value);

};

///This class is a common class between BaseDataLink and TParams
///It is mainly used to install tasks on connected data
class DataTaskInstaller {
public:

    template<class EVENT>
    inline void add_task_on_event(Base * i,LocalTask* t) { add_task_on_event(&typeid(EVENT),i,t); }

    template<class EVENT>
    inline void del_task_on_event(Base * i,LocalTask* t) { del_task_on_event(&typeid(EVENT),i,t); }

    virtual void add_task_on_event(const std::type_info * info, Base * i,LocalTask* t) = 0;

    virtual void del_task_on_event(const std::type_info * info, Base * i,LocalTask* t) = 0;

};

class BaseLocalTask : public virtual NamedObject {
public:
    virtual void updateValidity() = 0;

    virtual void execute(TaskEvent * ev) = 0;

    virtual unsigned getExecId() const = 0;
};

class BaseSignalHandler {
public:

    virtual const std::string & getName() const = 0;

    virtual void unregisterOutputSignal(BaseSignalOut * s) = 0;

    virtual void registerOutputSignal(BaseSignalOut * s) = 0;
};

///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual DataTaskInstaller, public virtual InternalDataOwner {
public:
    typedef std::shared_ptr<BaseConnectable> SPtr;
    typedef std::weak_ptr<BaseConnectable> WPtr;

    virtual bool canConnect(const std::type_info & ) { return false; }

    virtual void connect(BaseConnectable * ) {}

    virtual void disconnect(BaseConnectable * ) {}

    virtual void save_connection(core::helper::TreeElement::SPtr ) {}

    virtual bool load_connection(core::helper::TreeElement::SPtr ) { return true; }

    virtual const std::string & getName() const = 0;

    virtual const std::string & getHelp() const = 0;
};

class DeleteListener {
public:
    virtual void notify_deleted(BaseConnectable *) = 0;
};

class ConnectableDeleteNotifier : public virtual BaseConnectable {
public:
    virtual ~ConnectableDeleteNotifier() {
        notify_delete_to_listeners();
    }

    inline void addListner(DeleteListener * l) { m_listeners.insert(l); }

    inline void delListner(DeleteListener * l) { m_listeners.erase(l); }

protected:
    std::set<DeleteListener*> m_listeners;

    inline void notify_delete_to_listeners() {
        std::set<DeleteListener*> listeners = m_listeners;
        for (auto it=listeners.cbegin();it!=listeners.cend();it++)
            (*it)->notify_deleted(this);
    }
};


}
