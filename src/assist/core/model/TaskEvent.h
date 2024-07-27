#pragma once

#include <memory>
#include <functional>

namespace assist::core {

class BaseLink;
class LocalTask;
class TaskInputs;
class BaseDataContainer;
class BaseDataLink;
class BaseConnectable;
class Base;

class TaskEvent {
public:

    typedef std::shared_ptr<TaskEvent> SPtr;

    virtual ~TaskEvent() {}

    inline const std::type_info * getTypeInfo() const { return &typeid(*this); }

    template<class EVENT>
    inline EVENT * as() { return dynamic_cast<EVENT*>(this); }

    template<class EVENT>
    inline bool is() { return *getTypeInfo() == typeid(EVENT); }

    template<class EVENT>
    inline bool is(std::function<void()> f) {
        if (*getTypeInfo() != typeid(EVENT)) return false;
        f();
        return true;
    }

};

class TaskEvent_Connection : public TaskEvent {
public:
    typedef std::shared_ptr<TaskEvent_Connection> SPtr;

    TaskEvent_Connection(BaseConnectable * src,BaseConnectable * dst)
    : m_src(src)
    , m_dst(dst){}

    BaseConnectable * getSrc() { return m_src; }

    BaseConnectable * getDst() { return m_dst; }

private:
    BaseConnectable * m_src;
    BaseConnectable * m_dst;
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    typedef std::shared_ptr<TaskEvent_Disconnection> SPtr;

    TaskEvent_Disconnection(BaseConnectable * src,BaseConnectable * dst)
    : m_src(src)
    , m_dst(dst){}

    BaseConnectable * getSrc() { return m_src; }

    BaseConnectable * getDst() { return m_dst; }

private:
    BaseConnectable * m_src;
    BaseConnectable * m_dst;
};

class TaskEvent_Modification : public TaskEvent {
public:
    typedef std::shared_ptr<TaskEvent_Modification> SPtr;

    TaskEvent_Modification(BaseDataContainer * d = NULL)
    : m_data(d) {}

    BaseDataContainer * getData() { return m_data;}

private:
    BaseDataContainer * m_data;
};

class TaskEvent_TaskInvalidation : public TaskEvent {
public:
    typedef std::shared_ptr<TaskEvent_TaskInvalidation> SPtr;

    TaskEvent_TaskInvalidation(LocalTask * t)
    : m_task(t) {}

    inline LocalTask * getTask() { return m_task; }

private:
    LocalTask * m_task;
};

class TaskEvent_TaskValidation : public TaskEvent {
public:
    typedef std::shared_ptr<TaskEvent_TaskValidation> SPtr;

    TaskEvent_TaskValidation(LocalTask * t)
    : m_task(t) {}

    inline LocalTask * getTask() { return m_task; }

private:
    LocalTask * m_task;
};

class TaskEvent_DataValidation : public TaskEvent {
public:
    typedef std::shared_ptr<TaskEvent_DataValidation> SPtr;

    TaskEvent_DataValidation(BaseDataContainer * d)
    : m_data(d) {}

    BaseDataContainer * getData() { return m_data;}

private:
    BaseDataContainer * m_data;
};

class TaskEvent_DataInvalidation : public TaskEvent {
public:
    typedef std::shared_ptr<TaskEvent_DataInvalidation> SPtr;

    TaskEvent_DataInvalidation(BaseDataContainer * d)
    : m_data(d) {}

    BaseDataContainer * getData() { return m_data;}

private:
    BaseDataContainer * m_data;
};

}

namespace assist {

//specific event accepted by all signals
using TaskEvent_Any=core::TaskEvent;

}
