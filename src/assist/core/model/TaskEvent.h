#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

class TaskEvent {
public:

    typedef enum {
        EVENT_DEFAULT,
        EVENT_MODIFICATION,
        EVENT_CONNECTION,
        EVENT_DISCONNECTION
    } EventType;

    typedef std::shared_ptr<TaskEvent> SPtr;

    TaskEvent() : m_event(EVENT_DEFAULT) {}

    TaskEvent(EventType t) : m_event(t) {}

    EventType type() const { return m_event; }

    virtual ~TaskEvent() {}

private:
    EventType m_event;
};

class TaskEvent_Connection : public TaskEvent {
public:

    TaskEvent_Connection() : TaskEvent(EVENT_CONNECTION) {}

    static inline SPtr create() { return SPtr(new TaskEvent_Connection()); }
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    TaskEvent_Disconnection() : TaskEvent(EVENT_DISCONNECTION) {}

    static inline SPtr create() { return SPtr(new TaskEvent_Disconnection()); }
};

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification() : TaskEvent(EVENT_MODIFICATION) {}

    static inline SPtr create() { return SPtr(new TaskEvent_Modification()); }
};

//class TaskEvent_Delete : public TaskEvent {
//public:
//    static inline SPtr create() { return SPtr(new TaskEvent_Delete()); }
//};


}
