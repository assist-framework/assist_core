#pragma once

#include <memory>
#include <functional>

namespace assist::core {

class BaseLink;
class BaseDataSignal;
class BaseConnectable;
class Base;
class BaseData;
class BaseLocalTask;
class BaseParams;

// class TaskEvent {
// public:

//     typedef std::shared_ptr<TaskEvent> SPtr;

//     virtual ~TaskEvent() {}

//     inline const std::type_info * getTypeInfo() const { return &typeid(*this); }

//     template<class EVENT>
//     inline EVENT * as() { return dynamic_cast<EVENT*>(this); }

//     template<class EVENT>
//     inline bool is() { return *getTypeInfo() == typeid(EVENT); }

//     template<class EVENT>
//     inline bool is(std::function<void()> f) {
//         if (*getTypeInfo() != typeid(EVENT)) return false;
//         f();
//         return true;
//     }

// };

class TaskEvent_Connection {
public:
    TaskEvent_Connection(BaseConnectable * src,BaseConnectable * dst)
    : m_src(src)
    , m_dst(dst){}

    BaseConnectable * getSrc() { return m_src; }

    BaseConnectable * getDst() { return m_dst; }

private:
    BaseConnectable * m_src;
    BaseConnectable * m_dst;
};

class TaskEvent_Disconnection {
public:
    TaskEvent_Disconnection(BaseConnectable * src,BaseConnectable * dst)
    : m_src(src)
    , m_dst(dst){}

    BaseConnectable * getSrc() { return m_src; }

    BaseConnectable * getDst() { return m_dst; }

private:
    BaseConnectable * m_src;
    BaseConnectable * m_dst;
};

class TaskEvent_Modification {
public:
    TaskEvent_Modification(BaseData * d = NULL)
    : m_data(d) {}

    BaseData * getData() { return m_data;}

private:
    BaseData * m_data;
};

class TaskEvent_ParamModification {
public:
    TaskEvent_ParamModification(BaseParams * d = NULL)
    : m_data(d) {}

    BaseParams * getParam() { return m_data;}

private:
    BaseParams * m_data;
};

class TaskEvent_TaskInvalidation {
public:
    TaskEvent_TaskInvalidation(BaseLocalTask * t)
    : m_task(t) {}

    inline BaseLocalTask * getTask() { return m_task; }

private:
    BaseLocalTask * m_task;
};

class TaskEvent_TaskValidation {
public:
    TaskEvent_TaskValidation(BaseLocalTask * t)
    : m_task(t) {}

    inline BaseLocalTask * getTask() { return m_task; }

private:
    BaseLocalTask * m_task;
};

class TaskEvent_DataValidation {
public:
    TaskEvent_DataValidation(BaseData * d)
    : m_data(d) {}

    BaseData * getData() { return m_data;}

private:
    BaseData * m_data;
};

class TaskEvent_DataInvalidation {
public:
    TaskEvent_DataInvalidation(BaseData * d)
    : m_data(d) {}

    BaseData * getData() { return m_data;}

private:
    BaseData * m_data;
};

}
