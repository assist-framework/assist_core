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

class BaseInitParams {
public:
    const std::string m_name;
    const std::string m_help;
    ParametricContainer * m_owner;

    BaseInitParams(const std::string & name, const std::string & help, ParametricContainer * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};

template<class T>
class InitParams : public BaseInitParams {
public:
    const T & m_value;

    InitParams(const T & v, const std::string & name, const std::string & help, ParametricContainer * o)
    : BaseInitParams(name,help,o)
    , m_value(v)
    {}
};

template<class T>
class InitParamsValue : public BaseInitParams {
public:
    T m_value;

    InitParamsValue(const std::string & name, const std::string & help, ParametricContainer * o)
    : BaseInitParams(name,help,o)
    {}
};

//class ParametricObject : public ParametricContainer {
//    friend class ObjectFactory;
//public:

//    typedef std::shared_ptr<ParametricObject> SPtr;
//    typedef std::weak_ptr<ParametricObject> WPtr;

//    ParametricObject() {}

//    virtual ~ParametricObject() {}

//    virtual void setAttribute(const std::string & name, const std::string & value);

//};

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

class BaseData : public virtual Base {
public:
    typedef std::shared_ptr<BaseData> SPtr;
    typedef std::weak_ptr<BaseData> WPtr;

    virtual const std::string & getName() const = 0;

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual const void * getValueVoid() const = 0;

    virtual void * beginEditVoid() = 0;

    virtual long getNbModification() const = 0;

    virtual void endEdit() = 0;

    virtual void copyVoidValueFromData(BaseData * data) = 0;

    virtual void copyVoidValueToData(BaseData * data) const = 0;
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

class ConnectableInputTask : public virtual BaseConnectable {
public:
    virtual ~ConnectableInputTask() {}
};

class ConnectableDeleteNotifier;

class DeleteListener {
public:
    virtual void notify_deleted(ConnectableDeleteNotifier *) = 0;
};

class ConnectableDeleteNotifier {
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
