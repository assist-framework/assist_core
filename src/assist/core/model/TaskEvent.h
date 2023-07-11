#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

class TaskEvent {
public:

    typedef std::shared_ptr<TaskEvent> SPtr;

    virtual const std::type_info & getTypeInfo() { return typeid(*this); }

    virtual bool updateRequirements() = 0;

};

class TaskEvent_Connection : public TaskEvent {
public:

    TaskEvent_Connection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Connection()); }

    bool updateRequirements() override { return true; }
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    TaskEvent_Disconnection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Disconnection()); }

    bool updateRequirements() override { return true; }
};

class BaseDataContainer;

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification(BaseDataContainer * d)
    : m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_Modification(d)); }

    BaseDataContainer * getData() { return m_data;}

    bool updateRequirements() override { return false; }

private:
    BaseDataContainer * m_data;
};

class TaskEvent_TaskInvalidation : public TaskEvent {
public:
    TaskEvent_TaskInvalidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_TaskInvalidation()); }

    bool updateRequirements() override { return false; }

};

class TaskEvent_TaskValidation : public TaskEvent {
public:
    TaskEvent_TaskValidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_TaskValidation()); }

    bool updateRequirements() override { return false; }
};

class TaskEvent_DataValidation : public TaskEvent {
public:
    TaskEvent_DataValidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_DataValidation()); }

    bool updateRequirements() override { return true; }
};

}
