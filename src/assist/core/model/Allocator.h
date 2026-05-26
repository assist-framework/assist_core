#pragma once

#include <map>
#include <cmath>
#include <functional>
#include <string>
#include <unordered_set>
#include <algorithm>
#include <assist/core/model/Iterable.h>

namespace assist::core {

// Forward declarations
class ContainerContext;
class BaseNodeContext;


class BaseNode;
class BlockNode;
class BaseParams;
class InternalDataContainer;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class BaseDataSignal;
class BaseDataListInput;
class BaseConnectable;
class BaseDataOut;
class InternalDataOwner;

class BaseProxy;
class BaseMultiplexProxy;
class InputProxy;
class OutputProxy;

class BaseMultiplexorLinkInputAccessor;
class BaseMultiplexorLinkOutputAccessor;
class BaseMultiplexorSignalInputAccessor;
class BaseMultiplexorSignalOutputAccessor;

class BaseLinkContainer;
class ParamsContainer;

class BaseDataNode;
class BaseData;
class BaseLink;
class BaseSignalOut;
class TaskContainer;

class LocalTask;
class BaseLocalTask;

class BaseNodeContext;

class BaseInternalSignal;
class TaskInput_BaseConnectable;

class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class BaseDataListInput;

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

template<class T>
class TaskInput_OnSignal;

class TaskInput_OnAnySignal;

using Connection=std::pair<BaseConnectable*,BaseConnectable*>;


class Allocator {
public :

    struct Sentinelle {
        Sentinelle(const Allocator * a) {
            a->notify_delete_to_listeners();
        }
    };

    void add_delete_callback(void * key,std::function<void()> f);

    void del_delete_callback(void * key);

protected:
    Allocator() {}

    void notify_delete_to_listeners() const;

private:
    //must be called in the destructor of the most derived class
    virtual Sentinelle destroySentinelle() const = 0;
};

class BaseInitLink {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    BaseInitLink(const char * name, const char * help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

class BaseInitSignalOut {
public:
    const char * m_name;
    const char * m_help;
    BaseLocalTask * m_owner;

    BaseInitSignalOut(const char * name, const char * help, BaseLocalTask * o)
    : m_name(name),  m_help(help), m_owner(o) {}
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
class InitLinkDefault : public BaseInitLink {
public:
    T m_value;

    InitLinkDefault(const char * name, const char * help, BaseLinkContainer * o)
        : BaseInitLink(name,help,o)
    {}
};


template<class T>
class InitParamsDefault : public BaseInitParams {
public:
    T m_value;

    InitParamsDefault(const char * name, const char * help, ParamsContainer * o)
    : BaseInitParams(name,help,o)
    {}
};

template<class T>
class InitDataOutDefault : public BaseInitDataOut {
public:
    T m_value;

    InitDataOutDefault(const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitDataOut(name,help,o)
    {}
};



template<class T>
class InitLinkValue : public BaseInitLink {
public:
    T m_value;

    InitLinkValue(const T & v, const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitLink(name,help,o)
    , m_value(v)
    {}

//    InitLinkValue(T && v, const char * name, const char * help, BaseLinkContainer * o)
//    : BaseInitLink(name,help,o)
//    , m_value(std::move(v))
//    {}
};


template<class T>
class InitParamsValue : public BaseInitParams {
public:
    T m_value;

    // Pour les lvalues
    InitParamsValue(const T& v, const char* name, const char* help, ParamsContainer* o)
    : BaseInitParams(name, help, o)
    , m_value(v)  // copie
    {}

//    InitParamsValue(T && v, const char * name, const char * help, ParamsContainer * o)
//    : BaseInitParams(name,help,o)
//    , m_value(std::move(v))
//    {}
};

template<class T>
class InitDataOutValue : public BaseInitDataOut {
public:
    T m_value;

    InitDataOutValue(const T & v, const char * name, const char * help, BaseLinkContainer * o)
    : BaseInitDataOut(name,help,o)
    , m_value(v)
    {}

//    InitDataOutValue(T && v, const char * name, const char * help, BaseLinkContainer * o)
//    : BaseInitDataOut(name,help,o)
//    , m_value(std::move(v))
//    {}
};

class BaseInitTask {
public:
    const char * m_name;
    const char * m_help;
    TaskContainer * m_owner;

    BaseInitTask(const char * name, const char * help, TaskContainer * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o) {}
};

template<class T>
class InitTask : public BaseInitTask 
{
    using BaseInitTask::m_name;
    using BaseInitTask::m_help;
public:
    T * owner;

    InitTask(const char * name, const char * help, T * o)
    : BaseInitTask(name, help, o)
    , owner(o) {}
};

template<class OWNER>
struct InitDefault {
    OWNER * owner;
    const char* name;
    const char* help;

    InitDefault(OWNER * o,const char * n, const char * h)
        : owner(o), name(n), help(h) {}

    // BaseLink
    inline operator BaseInitLink() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitDefault: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return BaseInitLink(name, help, container);
    }

    // Params
    template<class T>
    inline operator InitParamsDefault<T>() const {
        static_assert(std::is_convertible<OWNER*, ParamsContainer*>::value,
                      "InitDefault: OWNER must inherit from ParamsContainer");
        ParamsContainer* container = static_cast<ParamsContainer*>(owner);
        return InitParamsDefault<T>(name, help, container);
    }

    // LinkDefault
    template<class T>
    inline operator InitLinkDefault<T>() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitDefault: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return InitLinkDefault<T>(name, help, container);
    }

    // DataOutDefault
    template<class T>
    inline operator InitDataOutDefault<T>() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitDefault: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return InitDataOutDefault<T>(name, help, container);
    }

    // Task
    template<class T>
    inline operator InitTask<T>() const {
        static_assert(std::is_convertible<OWNER*, TaskContainer*>::value,
                      "InitDefault: OWNER must inherit from TaskContainer");
        T* container = static_cast<T*>(owner);
        return InitTask<T>(name, help, container);
    }

    // SignalOut
    inline operator BaseInitSignalOut() const {
        static_assert(std::is_convertible<OWNER*, BaseLocalTask*>::value,
                      "InitDefault: OWNER must inherit from BaseLocalTask");
        BaseLocalTask* container = static_cast<BaseLocalTask*>(owner);
        return BaseInitSignalOut(name, help, container);
    }
};

template<class OWNER,class T>
struct InitFromValue {
    OWNER * owner;
    const T & value;
    const char* name;
    const char* help;

    InitFromValue(OWNER * o,const T & val,const char * n, const char * h)
        : owner(o), value(val), name(n), help(h) {}

    inline operator InitParamsValue<T>() const {
        static_assert(std::is_convertible<OWNER*, ParamsContainer*>::value,
                      "InitFromValue: OWNER must inherit from ParamsContainer");
        ParamsContainer* container = static_cast<ParamsContainer*>(owner);
        return InitParamsValue<T>(value, name, help, container);
    }

    inline operator InitDataOutValue<T>() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitFromValue: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return InitDataOutValue<T>(value, name, help, container);
    }

    inline operator InitLinkValue<T>() const {
        static_assert(std::is_convertible<OWNER*, BaseLinkContainer*>::value,
                      "InitFromValue: OWNER must inherit from BaseLinkContainer");
        BaseLinkContainer* container = static_cast<BaseLinkContainer*>(owner);
        return InitLinkValue<T>(value, name, help, container);
    }
};

// Helpers
template<class T>
inline InitDefault<T> make_initializer(T* obj, const char *name,const char * desc) {
    return InitDefault<T>(obj,name,desc);
}

template<class T,class VAL>
inline InitFromValue<T,VAL> make_initializer(T* obj,const VAL& val, const char *name,const char * desc) {
    return InitFromValue<T,VAL>(obj,val,name,desc);
}

#define _init(...) make_initializer(this, __VA_ARGS__)

class BaseConnectableOwner {
public:

    virtual ~BaseConnectableOwner() {}

    virtual ContainerContext * getContainerContext() const = 0;

    virtual const char * getName() const = 0;
};

class ParamsContainer {
    friend class BaseParams;
    friend class BaseAllocator;

private:
    std::vector<BaseParams*> m_params;//must be declared first because it is used in the constructor of data

public:

    virtual ~ParamsContainer() {}

    virtual Iterable<BaseParams> getParams() const;

    virtual Iterable<BaseConnectable> getConnectableParams() const;

    virtual void registerParam(BaseParams* d) {
        auto it = std::find(m_params.begin(), m_params.end(), d);
        if (it == m_params.end()) m_params.push_back(d);
    }

    void unregisterParam(BaseParams* d)      {
        auto it = std::find(m_params.begin(), m_params.end(), d);
        if (it != m_params.end()) m_params.erase(it);
    }

    BaseParams * getParam(const std::string & name);

    BaseParams * getParam(const BaseParams * p);

    void setParam(const std::string & name, const std::string & value);

};

}
