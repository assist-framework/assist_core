#pragma once

#include <set>
#include <cmath>
#include <memory>
#include <functional>

namespace assist::core {

// Forward declarations

class TaskRequirements;
class TaskInputs;

class InternalDataContainer;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class BaseDataContainer;
class BaseDataListInput;
class BaseConnectable;
class LocalTask;
class TaskEvent;
class BaseDataOut;
class InternalDataOwner;

class BaseLinkContainer;
class ParamsContainer;

class BaseDataNode;
class BaseParams;
class BaseLink;
class BaseSignalIn;
class BaseSignalOut;

class BaseLocalTask;

template<class T>
class DataLinkIn;

template<class T>
class DataLinkOut;

template<class T>
class DataLinkInOut;

template<class T>
class DataListInput;

template<class T>
class Params;

template<class T>
class DataOut;

// Classe Allocator
class BaseAllocator {
public :
    typedef std::unique_ptr<BaseAllocator> UPtr;

    BaseAllocator(std::function<void()> create,std::function<void()> destroy)
    : m_destroy(destroy) {
        create();
    }

    BaseAllocator(std::function<void()> destroy)
    : m_destroy(destroy) {}

    virtual ~BaseAllocator() {
        m_destroy();
    }

    static UPtr create(std::function<void()> create,std::function<void()> destroy);

    static UPtr create_SignalIn(BaseLinkContainer * owner,BaseSignalIn * s);

    static UPtr create_SignalOut(BaseLinkContainer * owner,BaseSignalOut * s);

    static UPtr create_DataOut(BaseLinkContainer * owner,BaseDataOut * s);

    static UPtr create_InputLink(BaseLinkContainer * owner,BaseDataLinkIn * s);

    static UPtr create_OutputLink(BaseLinkContainer * owner,BaseDataLinkOut * s);

    static UPtr create_InOutputLink(BaseLinkContainer * owner,BaseDataLinkInOut * s);

    static UPtr create_ListInput(BaseLinkContainer * owner,BaseDataListInput * s);

    static UPtr create_Params(ParamsContainer * owner,BaseParams * s);

    inline UPtr duplicate() { return UPtr(new BaseAllocator(m_destroy)); }

private:
    std::function<void()> m_destroy;
};

class DeleteNotifyer;

class DeleteListener {
public:
    virtual void notify_deleted(DeleteNotifyer *) = 0;
};

class DeleteNotifyer {
    friend class BaseAllocator;

public:


    inline void addListner(DeleteListener * l) { m_listeners.insert(l); }

    inline void delListner(DeleteListener * l) { m_listeners.erase(l); }

protected:
    std::set<DeleteListener*> m_listeners;

    //for ce child to have an allocator
    virtual const BaseAllocator::UPtr & getAllocator() const = 0;

protected:
    inline void notify_delete_to_listeners() {
        std::set<DeleteListener*> listeners = m_listeners;
        for (auto it=listeners.cbegin();it!=listeners.cend();it++)
            (*it)->notify_deleted(this);
        m_listeners.clear();
    }
};

class InitSignalIn {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    InitSignalIn(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

class InitSignalOut {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    InitSignalOut(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};

class BaseInitLink {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    BaseInitLink(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

template<class T>
class TInitLinkRef : public BaseInitLink {
public:
    T m_value;

    TInitLinkRef(const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitLink(name,help,o)
    {}
};

template<class T>
class TInitLinkVal : public BaseInitLink {
public:
    const T & m_value;

    TInitLinkVal(const T & v, const char * name, const char * help, BaseLinkContainer * o)
        : BaseInitLink(name,help,o)
        , m_value(v)
    {}
};

class BaseInitParams {
public:
    const char * m_name;
    const char * m_help;
    ParamsContainer * m_owner;

    BaseInitParams(const char * name, const char * help, ParamsContainer * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};


template<class T>
class InitParamsValue : public BaseInitParams {
public:
    const T & m_value;

    InitParamsValue(const T & v, const char * name, const char * help, ParamsContainer * o)
    : BaseInitParams(name,help,o)
    , m_value(v)
    {}
};

template<class T>
class InitParams : public BaseInitParams {
public:
    T m_value;

    InitParams(const char * name, const char * help, ParamsContainer * o)
    : BaseInitParams(name,help,o)
    {}
};

class BaseInitDataOut {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    BaseInitDataOut(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};

template<class T>
class InitDataOutValue : public BaseInitDataOut {
public:
    const T & m_value;

    InitDataOutValue(const T & v, const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitDataOut(name,help,o)
    , m_value(v)
    {}
};

template<class T>
class InitDataOut : public BaseInitDataOut {
public:
    T m_value;

    InitDataOut(const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitDataOut(name,help,o)
    {}
};





}
