#pragma once

#include <memory>

namespace assist::core {

class BaseLink;

class TaskEvent {
public:
    typedef std::shared_ptr<TaskEvent> SPtr;

    virtual ~TaskEvent() {}
};

class TaskEvent_Connection : public TaskEvent {
public:
    static inline SPtr create() { return SPtr(new TaskEvent_Connection()); }
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    static inline SPtr create() { return SPtr(new TaskEvent_Disconnection()); }
};

class TaskEvent_Modification : public TaskEvent {
public:
    static inline SPtr create() { return SPtr(new TaskEvent_Modification()); }
};

//class TaskEvent_Delete : public TaskEvent {
//public:
//    static inline SPtr create() { return SPtr(new TaskEvent_Delete()); }
//};


}
