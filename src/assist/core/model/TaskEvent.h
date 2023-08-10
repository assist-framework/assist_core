#pragma once

#include <memory>
#include <functional>

namespace assist::core {

class BaseLink;
class LocalTask;
class TaskInputs;
class BaseDataContainer;
class BaseDataLink;
class BaseConnectableLink;

class TaskEvent {
public:

    typedef std::shared_ptr<TaskEvent> SPtr;

    virtual const std::type_info & getTypeInfo() const { return typeid(*this); }

    template<class EVENT>
    inline EVENT * as() { return (EVENT*) this; }

    template<class EVENT>
    inline bool is() { return getTypeInfo() == typeid(EVENT); }

    template<class EVENT>
    inline bool is(std::function<void()> f) {
        if (getTypeInfo() != typeid(EVENT)) return false;
        f();
        return true;
    }

    template<class EVENT, class... ARGS>
    static inline SPtr create(ARGS... args) {
        return SPtr( new EVENT(args...));
    }

    template<class EVENT>
    static inline SPtr create() {
        return SPtr( new EVENT());
    }

    virtual void * trigger_object() = 0;

};

class TaskEvent_Connection : public TaskEvent {
public:

    TaskEvent_Connection(BaseConnectableLink * l)
    : m_link(l) {}

    static inline SPtr create(BaseConnectableLink * l) { return SPtr(new TaskEvent_Connection(l)); }

    BaseConnectableLink * getLink() { return m_link; }

    void * trigger_object() override { return m_link; }

private:
    BaseConnectableLink * m_link;
};

class TaskEvent_Disconnection : public TaskEvent {
public:
    TaskEvent_Disconnection(BaseConnectableLink * l)
    : m_link(l) {}

    static inline SPtr create(BaseConnectableLink * l) { return SPtr(new TaskEvent_Disconnection(l)); }

    BaseConnectableLink * getLink() { return m_link; }

    void * trigger_object() override { return m_link; }

private:
    BaseConnectableLink * m_link;
};

class TaskEvent_Modification : public TaskEvent {
public:
    TaskEvent_Modification(BaseDataContainer * d)
    : m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_Modification(d)); }

    BaseDataContainer * getData() { return m_data;}

    void * trigger_object() override { return m_data; }

private:
    BaseDataContainer * m_data;
};

class TaskEvent_TaskInvalidation : public TaskEvent {
public:
    TaskEvent_TaskInvalidation(LocalTask * t)
    : m_task(t) {}

    static inline SPtr create(LocalTask * t) { return SPtr(new TaskEvent_TaskInvalidation(t)); }

    void * trigger_object() override { return m_task; }

private:
    LocalTask * m_task;
};

class TaskEvent_TaskValidation : public TaskEvent {
public:
    TaskEvent_TaskValidation(LocalTask * t)
    : m_task(t) {}

    static inline SPtr create(LocalTask * t) { return SPtr(new TaskEvent_TaskValidation(t)); }

    void * trigger_object() override { return m_task; }

private:
    LocalTask * m_task;
};

class TaskEvent_DataValidation : public TaskEvent {
public:
    TaskEvent_DataValidation(BaseDataContainer * d)
    : m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_DataValidation(d)); }

    BaseDataContainer * getData() { return m_data;}

    void * trigger_object() override { return m_data; }

private:
    BaseDataContainer * m_data;
};

class TaskEvent_DataInvalidation : public TaskEvent {
public:
    TaskEvent_DataInvalidation(BaseDataContainer * d)
    : m_data(d) {}

    static inline SPtr create(BaseDataContainer * d) { return SPtr(new TaskEvent_DataInvalidation(d)); }

    BaseDataContainer * getData() { return m_data;}

    void * trigger_object() override { return m_data; }

private:
    BaseDataContainer * m_data;
};

}
