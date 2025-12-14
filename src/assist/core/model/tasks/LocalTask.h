#pragma once

#include <string>
#include <cmath>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/InternalData.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/links/Signals.h>

namespace assist::core {

class Base;
class TaskNode;
class BaseLink;

// Classe locale avec variadic template
class LocalTask : public virtual BaseLocalTask { // héritage multiple sur le pack Ts
    friend class TaskConstructor;
    friend class TaskContainer;
    friend class BaseAllocator;
    friend class TaskBuilder;
public:

    class LocalTaskPolicy : public BaseTaskPolicy {
        friend class LocalTask;
    public:

        BaseLocalTask * getTask() override { return m_task; }

    protected:
        LocalTask * m_task;

        LocalTaskPolicy(LocalTask * l)
        : m_task(l) {}
    };

    class IntenalSignalOut : public BaseSignalOut {
        friend class LocalTask;
    public:

        IntenalSignalOut(BaseSignal * signal,const BaseInitSignalOut & init)
        : BaseSignalOut(init)
        , m_signal(signal) {
            m_owner->registerSignalOut(this);
        }

        virtual ~IntenalSignalOut() {
            m_owner->unregisterSignalOut(this);
        }

        BaseSignal * getSignal() override { return m_signal; }

        const std::type_info& getTypeInfo() const override {
            return m_signal->getTypeInfo();
        }

        Allocator * allocator() override { return &m_allocator; }

    private:
        Allocator m_allocator;
        BaseSignal * m_signal;
    };


    LocalTask(const BaseInitTask & init)
    : m_owner(init.m_owner)
    , m_sub_task_name(init.m_name)
    , m_sub_task_desc(init.m_help)
    , m_internal_data(this)
    , m_policy(this)
    {
        owner()->register_task(this);
    }

    virtual ~LocalTask() {
        owner()->unregister_task(this);
    }

    BaseTaskPolicy * getPolicy() override { return &m_policy; }

    BaseLocalTask * getTask() { return this; }

    inline TaskContainer * owner() { return m_owner;}

    inline const TaskContainer * owner() const { return m_owner;}

    InternalDataContainer & internalData() override { return m_internal_data; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return m_sub_task_name; }

    const char * getHelp() const override { return m_sub_task_desc; }

    unsigned execID() override { return m_owner->execID(this); }

    std::string getPath() const override { return m_owner->getPath(); }

protected:
    TaskContainer * m_owner;
    const char * m_sub_task_name;
    const char * m_sub_task_desc;
    InternalDataContainer m_internal_data;
    LocalTaskPolicy m_policy;
    std::vector<std::shared_ptr<BaseSignalOut>> m_dynamic_signals;

    template<class T, typename... ARGS>
    void addInput(ARGS&&... args) {
        std::shared_ptr<BaseTaskInput> sptr(new typename T::Policy(args...));
        m_policy.addInput(sptr);
    }

    template<class T, typename... ARGS>
    void addRequirement(ARGS&&... args) {
        std::shared_ptr<BaseTaskRequirement> sptr(new typename T::Policy(args...));
        m_policy.addRequirement(sptr);
    }

    void addSignalOut(core::BaseSignal * sig,const char * name, const char * help) {
        core::BaseInitSignalOut init(name,help,this);
        std::shared_ptr<BaseSignalOut> sptr(new IntenalSignalOut(sig,init));
        // sptr->addSignal(sig); // quick fix waiting for a better implementation of signal out in dynamic task
        m_dynamic_signals.push_back(sptr);
    }
};


class TaskBuilder {
public:
    TaskBuilder(LocalTask & task)
    : m_task(task) {}

    virtual ~TaskBuilder() {
        // m_task.getPolicy()->finalize(&m_task);
    }

    template<class T, typename... ARGS>
    TaskBuilder& addInput(ARGS&&... args) {
        m_task.addInput<T>(args...);
        return *this;
    }

    template<class T, typename... ARGS>
    TaskBuilder& addRequirement(ARGS&&... args) {
        m_task.addRequirement<T>(args...);
        return *this;
    }

    TaskBuilder& addSignalOut(core::BaseSignal * sig,const char * name, const char * help) {
        m_task.addSignalOut(sig,name,help);
        return *this;
    }

    TaskBuilder(const TaskBuilder&) = delete;
    TaskBuilder& operator=(const TaskBuilder&) = delete;

    TaskBuilder(TaskBuilder&&) = default;
    TaskBuilder& operator=(TaskBuilder&&) = default;

private:
    LocalTask & m_task;
};


}


namespace assist {

using LocalTask=core::LocalTask;

}


