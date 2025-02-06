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
class BaseSignalIn;
class BaseSignalOut;
class BaseDataContainer;
class BaseDataListInput;
class BaseConnectable;
class BaseDataContainer;
class BaseParameter;
class LocalTask;
class TaskEvent;
class BaseSignalHandler;

template<class T>
class Params;

template<class T>
class DataLinkInOut;

class Base {
public:
    typedef std::shared_ptr<Base> SPtr;
    typedef std::weak_ptr<Base> WPtr;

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

    virtual void registerInputSignal(BaseSignalIn* l) = 0;

    virtual void registerListInput(BaseDataListInput* l) = 0;

    virtual void unregisterInputLink(BaseDataLinkIn* l) = 0;

    virtual void unregisterOutputLink(BaseDataLinkOut* l) = 0;

    virtual void unregisterInOutputLink(BaseDataLinkInOut* l) = 0;

    virtual void unregisterInputSignal(BaseSignalIn * l) = 0;

    virtual void unregisterListInput(BaseDataListInput* l) = 0;

    virtual void notify_connection(BaseConnectable * src,BaseConnectable * dst) = 0;

    virtual void notify_disconnection(BaseConnectable * src,BaseConnectable * dst) = 0;

};

class InitSignalIn {
public:
    const std::string m_name;
    const std::string m_help;
    BaseLinkContainer * m_owner;

    InitSignalIn(const std::string & name, const std::string & help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

class InitSignalOut {
public:
    const std::string m_name;
    const std::string m_help;
    BaseSignalHandler * m_owner;

    InitSignalOut(const std::string & name, const std::string & help, BaseSignalHandler * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};

class BaseInitLink {
public:
    const std::string m_name;
    const std::string m_help;
    BaseLinkContainer * m_owner;

    BaseInitLink(const std::string & name, const std::string & help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

template<class T>
class TInitLinkVal : public BaseInitLink {
public:
    T m_value;

    TInitLinkVal(const std::string & name, const std::string & help, BaseLinkContainer * o)
    : BaseInitLink(name,help,o)
    {}
};

template<class T>
class TInitLinkRef : public BaseInitLink {
public:
    const T & m_value;

    TInitLinkRef(const T & v, const std::string & name, const std::string & help, BaseLinkContainer * o)
        : BaseInitLink(name,help,o)
        , m_value(v)
    {}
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
    inline void add_task_on_event(BaseConnectable * i,LocalTask* t) { add_task_on_event(typeid(EVENT),i,t); }

    template<class EVENT>
    inline void del_task_on_event(BaseConnectable * i,LocalTask* t) { del_task_on_event(typeid(EVENT),i,t); }

    virtual void add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) = 0;

    virtual void del_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) = 0;

};

class BaseLocalTask : public virtual NamedObject {
public:
    virtual void updateValidity() = 0;

    virtual void execute(TaskEvent * ev) = 0;

    virtual unsigned getExecId() const = 0;

    virtual unsigned long getNbExec() const = 0;
};

class BaseSignalHandler {
public:

    virtual const std::string & getName() const = 0;

    virtual void unregisterOutputSignal(BaseSignalOut * s) = 0;

    virtual void registerOutputSignal(BaseSignalOut * s) = 0;

};

class ConnectionLoading {
public:

    typedef std::shared_ptr<ConnectionLoading> SPtr;

    bool load();
    static SPtr create(size_t id, core::helper::TreeElement::SPtr e);
    static SPtr create(core::helper::TreeElement::SPtr e);

    bool isLoaded() { return m_loaded; }

    static void steal_connections(helper::TreeElement::SPtr rootElement,std::vector<ConnectionLoading::SPtr> & connections);

    static void load_connections(std::vector<ConnectionLoading::SPtr> & connections);

    friend inline std::ostream& operator << ( std::ostream& out, const ConnectionLoading & c) {
        return out << " src_id:" << c.m_src_id
                   << " src_pin:" << c.m_src_pin
                   << " src_type:" << c.m_src_type
                   << " dst_id:" << c.m_dst_id
                   << " dst_pin:" << c.m_dst_pin
                   << " dst_type:" << c.m_dst_type;
    }

//    void printError();

private:
    ConnectionLoading()
    : m_src_id(0)
    , m_dst_id(0)
    , m_loaded(false)
    {}

    size_t m_src_id;
    std::string m_src_pin;
    std::string m_src_type;
    size_t m_dst_id;
    std::string m_dst_pin;
    std::string m_dst_type;
    bool m_loaded;
};


///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual DataTaskInstaller, public virtual InternalDataOwner {
public:

    typedef std::shared_ptr<BaseConnectable> SPtr;
    typedef std::weak_ptr<BaseConnectable> WPtr;

    BaseConnectable()
    : m_flag(0) {}

    typedef enum {
        NO_SAVE = 1<<1,
        SAVE_XML = 1<<2,
    } FlagConnectable;

    virtual bool canAddInput(BaseConnectable * ) = 0;

    virtual bool canAddOutput(BaseConnectable * ) = 0;

    virtual void addInput(BaseConnectable * ) = 0;

    virtual void addOutput(BaseConnectable * ) = 0;

    virtual void delInput(BaseConnectable * ) = 0;

    virtual void delOutput(BaseConnectable * ) = 0;

    virtual void getInputs(std::vector<BaseConnectable *> & c) const = 0;

    virtual void getOutputs(std::vector<BaseConnectable *> & c) const = 0;

    virtual bool hasInput() const = 0;

    virtual bool hasOutput() const = 0;

    virtual void save_connection(core::helper::TreeElement::SPtr parent);

    virtual const std::string & getName() const = 0;

    virtual const std::string & getHelp() const = 0;

    inline void addFlag(FlagConnectable f) { m_flag |= f; }

    inline void delFlag(FlagConnectable f) { m_flag &= ~f; }

    inline bool hasFlag(FlagConnectable f) const { return m_flag & f; }

    virtual unsigned getNbEvent(BaseConnectable *) const { return 0; }

protected:
    int m_flag;

    bool doSaveConnection(core::helper::TreeElement::SPtr connection, BaseConnectable * c, const std::string & prefix, std::string type);

};

class DeleteListener {
public:
    virtual void notify_deleted(BaseConnectable *) = 0;
};

class ConnectableInputTask : public virtual BaseConnectable {
public:
    virtual ~ConnectableInputTask() {}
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
        m_listeners.clear();
    }
};


template<bool>
class CopyData;

template<>
class CopyData<true> {
public:
    template<class T1>
    static inline void doCopy(T1 & dst, const T1 & src) { dst = src; }

};

template<>
class CopyData<false> {
public:
    template<class T1>
    static inline void doCopy(T1 & , const T1 & ) {
        std::cerr << "Error copy operator is not defined for " << helper::NameDecoder::decodeFullClassName(typeid(T1)) << std::endl;
    }

};


}
