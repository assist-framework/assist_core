#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

class TaskEvent {
public:

    typedef std::shared_ptr<TaskEvent> SPtr;

    TaskEvent() = default;

	virtual ~TaskEvent() = default;

    static inline SPtr create() { return SPtr(new TaskEvent()); }

    virtual const std::type_info & getType() { return typeid(*this); }

};

class TaskEvent_Connection : public TaskEvent {
public:

    TaskEvent_Connection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Connection()); }
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    TaskEvent_Disconnection() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_Disconnection()); }
};

class BaseDataContainer;

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification(BaseDataContainer * d)
    : m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_Modification(d)); }

    BaseDataContainer * getData() { return m_data;}

private:
    BaseDataContainer * m_data;
};

class TaskEvent_TaskInvalidation : public TaskEvent {
public:
    TaskEvent_TaskInvalidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_TaskInvalidation()); }

};

class TaskEvent_TaskValidation : public TaskEvent {
public:
    TaskEvent_TaskValidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_TaskValidation()); }
};

class TaskEvent_DataInvalidation : public TaskEvent {
public:
    TaskEvent_DataInvalidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_DataInvalidation()); }
};

class TaskEvent_DataValidation : public TaskEvent {
public:
    TaskEvent_DataValidation() = default;

    static inline SPtr create() { return SPtr(new TaskEvent_DataValidation()); }
};

}
