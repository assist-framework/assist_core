#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

class TaskEvent {
public:

    typedef std::shared_ptr<TaskEvent> SPtr;

    typedef enum {
        REQUIREMENT = 1 ,
        CONDITION = 1<<1,
        INPUT = 1 << 2
    } EventType;

    virtual const std::type_info & getTypeInfo() { return typeid(*this); }

    virtual int getEventType() = 0;

};

class TaskEvent_Connection : public TaskEvent {
public:

    TaskEvent_Connection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Connection()); }

    int getEventType() override { return REQUIREMENT; }
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    TaskEvent_Disconnection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Disconnection()); }

    int getEventType() override { return REQUIREMENT; }
};

class BaseDataContainer;

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification(BaseDataContainer * d)
    : m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_Modification(d)); }

    BaseDataContainer * getData() { return m_data;}

    int getEventType() override { return INPUT; }

private:
    BaseDataContainer * m_data;
};

class TaskEvent_TaskInvalidation : public TaskEvent {
public:
    TaskEvent_TaskInvalidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_TaskInvalidation()); }

    int getEventType() override { return REQUIREMENT|INPUT; }

};

class TaskEvent_TaskValidation : public TaskEvent {
public:
    TaskEvent_TaskValidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_TaskValidation()); }

    int getEventType() override { return REQUIREMENT|INPUT; }
};

class TaskEvent_DataValidation : public TaskEvent {
public:
    TaskEvent_DataValidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_DataValidation()); }

    int getEventType() override { return REQUIREMENT|INPUT; }
};

}
