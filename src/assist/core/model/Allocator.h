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

    static UPtr create_Params(ParamsContainer * owner,BaseData * s);

    static UPtr create_Task(TaskContainer * owner,LocalTask * s);

    // inline UPtr duplicate() { return UPtr(new BaseAllocator(m_destroy)); }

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
    std::vector<std::shared_ptr<BaseData>> m_setData;//must be declared first because it is used in the constructor of data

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

    inline const std::vector<std::shared_ptr<BaseData> > & getParams() const {
        return m_setData;
    }

    std::weak_ptr<BaseData> getParam(const std::string & name);

    std::weak_ptr<BaseData> getParam(const BaseData * p);

    void setParam(const std::string & name, const std::string & value);
};


}
