#pragma once

#include <memory>
#include <functional>
#include <assist/core/model/Allocator.h>

namespace assist::core {

// class BaseLink;
// class BaseDataSignal;
// class BaseConnectable;
// class Base;
// class BaseData;
// class BaseLocalTask;
// class BaseParams;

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
    TaskEvent_ParamModification(core::BaseDataSignal * d = NULL)
    : m_data(d) {}

    BaseDataSignal * getParam() { return m_data;}

private:
    BaseDataSignal * m_data;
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
