#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

class TaskEvent {
    friend class TaskEvent_Connection;
    friend class TaskEvent_Disconnection;
    friend class TaskEvent_Modification;

public:

    typedef enum {
        EVENT_DEFAULT,
        EVENT_MODIFICATION,
        EVENT_CONNECTION,
        EVENT_DISCONNECTION
    } EventType;

    typedef std::shared_ptr<TaskEvent> SPtr;

    TaskEvent() : m_event(EVENT_DEFAULT) {}



    EventType type() const { return m_event; }

    virtual ~TaskEvent() {}

private:
    EventType m_event;

    TaskEvent(EventType t) : m_event(t) {}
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

class BaseDataContainer;

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification(BaseDataContainer * d)
    : TaskEvent(EVENT_MODIFICATION)
    , m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_Modification(d)); }

    BaseDataContainer * getData() { return m_data;}

private:
    BaseDataContainer * m_data;
};

//class TaskEvent_Delete : public TaskEvent {
//public:
//    static inline SPtr create() { return SPtr(new TaskEvent_Delete()); }
//};


}
