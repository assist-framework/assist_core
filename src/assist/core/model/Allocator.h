#pragma once

#include <map>
#include <cmath>
#include <iostream>
#include <functional>

namespace assist::core {

// Forward declarations

class TaskRequirements;
class TaskInputs;

class InternalDataContainer;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class BaseDataSignal;
class BaseDataListInput;
class BaseConnectable;
class LocalTask;
class TaskEvent;
class BaseDataOut;
class InternalDataOwner;

class BaseLinkContainer;
class ParamsContainer;

class BaseDataNode;
class BaseData;
class BaseLink;
class BaseSignalIn;
class BaseSignalOut;

class BaseLocalTask;

class TaskContainer;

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

class Allocator {
public :

    virtual ~Allocator() {
        notify_delete_to_listeners();
    }

    inline void add_delete_callback(void * key,std::function<void()> f) { m_delete_callback[key] = f; }

    inline void del_delete_callback(void * key) { m_delete_callback.erase(key); }

private:
    std::map<void*,std::function<void()>> m_delete_callback;

    inline void notify_delete_to_listeners() {
        for (auto it=m_delete_callback.cbegin();it!=m_delete_callback.cend();it++)
            it->second();
    }
};

class BaseInitLink {
public:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;

    BaseInitLink(const char * name, const char * help, BaseLinkContainer * o)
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
    const T & m_value;

    InitLinkValue(const T & v, const char * name, const char * help, BaseLinkContainer * o)
        : BaseInitLink(name,help,o)
        , m_value(v)
    {}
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
class InitDataOutValue : public BaseInitDataOut {
public:
    const T & m_value;

    InitDataOutValue(const T & v, const char * name, const char * help, BaseLinkContainer * o)
        : BaseInitDataOut(name,help,o)
        , m_value(v)
    {}
};

class BaseInitTask {
public:

    const char * m_name;
    const char * m_help;
    TaskContainer * m_owner;
    std::function<void(TaskEvent *)> function;

    BaseInitTask(const char * name, const char * help, std::function<void(TaskEvent *)> c, TaskContainer * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o)
        , function(c) {}
};


class Initializer {
public:

    virtual ~Initializer() {}

    struct InitFromNodeDefault {
        Initializer * owner;
        const char* name;
        const char* help;

        inline operator BaseInitLink() const {
            return BaseInitLink(name,help,owner->as_link_container());
        }

        template<class T>
        inline operator InitParamsDefault<T>() const {
            return InitParamsDefault<T>(name,help,owner->as_params_container());
        }

        template<class T>
        inline operator InitLinkDefault<T>() const {
            return InitDataOutDefault<T>(name,help,owner->as_link_container());
        }

        template<class T>
        inline operator InitDataOutDefault<T>() const {
            return InitDataOutDefault<T>(name,help,owner->as_link_container());
        }
    };

    template<class T>
    struct InitFromNodeValue {
        const T & value;
        Initializer * owner;
        const char* name;
        const char* help;

        inline operator InitParamsValue<T>() const {
            return InitParamsValue<T>(value,name,help,owner->as_params_container());
        }

        inline operator InitDataOutValue<T>() const {
            return InitDataOutValue<T>(value,name,help,owner->as_link_container());
        }

        inline operator InitLinkValue<T>() const {
            return InitLinkValue<T>(value,name,help,owner->as_link_container());
        }
    };

    struct InitTaskFromNode {
        std::function<void(core::TaskEvent*)> function;
        Initializer * owner;
        const char* name;
        const char* help;

        inline operator BaseInitTask() const {
            return BaseInitTask(name, help, function, owner->as_task_container());
        }
    };

    inline InitFromNodeDefault _init(const char* name, const char* help) {
        return InitFromNodeDefault{this, name, help};
    }

    template<class T>
    inline InitFromNodeValue<T> _init(const T & v,const char* name, const char* help) {
        return InitFromNodeValue<T>{v, this, name, help};
    }

    template<typename OWNER>
    inline InitTaskFromNode _init(void (OWNER::*method)(core::TaskEvent* ), const char* name, const char* help) {
        auto fct = std::bind(method,dynamic_cast<OWNER*>(this),std::placeholders::_1);
        return InitTaskFromNode{fct, this, name, help};
    }

    inline InitTaskFromNode _init(std::function<void(core::TaskEvent*)> fct, const char* name, const char* help) {
        return InitTaskFromNode{fct, this, name, help};
    }

private:
    ParamsContainer* as_params_container();

    BaseLinkContainer * as_link_container();

    TaskContainer * as_task_container();
};



/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class ParamsContainer : public virtual Initializer {
    friend class BaseData;
    friend class BaseAllocator;

private:
    std::vector<BaseData*> m_setData;//must be declared first because it is used in the constructor of data

    // --- helpers génériques ---
    template <typename VEC, typename T>
    void doRegister(VEC& vec, T* d) {
        auto it = std::find(vec.begin(), vec.end(), d);
        if (it == vec.end()) {
            vec.push_back(d);
        }
    }

    template <typename VEC, typename T>
    void doUnregister(VEC& vec, T* d) {
        auto it = std::find(vec.begin(), vec.end(), d);
        if (it != vec.end()) {
            vec.erase(it);
        }
    }


public:
    virtual ~ParamsContainer() {}

    template<class T>
    inline InitParamsValue<T> initParams(Params<T> * , const T & v, const char * name, const char * help) {
        return InitParamsValue<T>(v,name,help,this);
    }

    template<class T>
    inline InitParamsDefault<T> initParams(Params<T> * , const char * name, const char * help) {
        return InitParamsDefault<T>(name,help,this);
    }

    inline const std::vector<BaseData*> & getParams() const {
        return m_setData;
    }

    // wrappers pour chaque conteneur
    void registerParam(BaseData* d)        { doRegister(m_setData, d); }

    void unregisterParam(BaseData* d)      { doUnregister(m_setData, d); }

    BaseData * getParam(const std::string & name);

    BaseData * getParam(const BaseData * p);

    void setParam(const std::string & name, const std::string & value);
};


}
