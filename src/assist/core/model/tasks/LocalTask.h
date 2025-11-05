#pragma once

#include <string>
#include <cmath>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/links/Signals.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/tasks/TaskEvent.h>

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {

class Base;
class TaskNode;
class BaseLink;

class ConditionalTask {
public:
    virtual void unintall_requirements_on_links() = 0;

    virtual bool is_requirement_met() = 0;

};

class InstallableTask {
public:
    virtual void intall_inputs_on_links() = 0;

    virtual void unintall_inputs_on_links() = 0;

};

// Classe locale avec variadic template
template <class OWNER>
class LocalTask : public virtual core::BaseLocalTask,
                  public virtual ConditionalTask,
                  public virtual InstallableTask { // héritage multiple sur le pack Ts

    friend class TaskConstructor;
    friend class TaskContainer;
    friend class BaseAllocator;
public:

    using ThisType = LocalTask<OWNER>; // alias propre et générique
    using LocalTaskType = ThisType;    // alias alternatif si tu veux garder le nom "LocalTask"

    Signal<TaskEvent_TaskInvalidation> signal_task_invalidation;
    Signal<TaskEvent_TaskValidation> signal_task_validation;

    LocalTask(const BaseInitTask & init)
    : m_owner(dynamic_cast<OWNER*>(init.m_owner))
    , m_sub_task_name(init.m_name)
    , m_sub_task_desc(init.m_help)
    , m_internal_data(this)
    , m_numberOfExecution(0)
    , m_valid(false)
    , m_executing(false) {
        init_task();

        m_deallocator.add_delete_callback(this,[this]() {
            destroy_task();
        });
    }

    virtual ~LocalTask() {}

    BaseLocalTask * getTask() { return this; }

    inline OWNER * owner() { return m_owner;}

    unsigned long getNumberOfExecution() const { return m_numberOfExecution; }

//    const std::vector<TaskRequirements::SPtr > & getRequirements() override { return m_requirements; }

//    inline bool isRequirementMet() {
//        for (unsigned i=0;i<m_requirements.size();i++)
//            if (! m_requirements[i]->canExecute())
//                return false;
//        return true;
//    }

    InternalDataContainer & internalData() override { return m_internal_data; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    void setExecId(unsigned i) override { m_exec_id = i; }

    void updateValidity() override {
        bool prev_valid = isValid();

        checkValidity();

        if (!prev_valid && isValid()) {
            intall_inputs_on_links();
            notify_task_validate();
        } else if (prev_valid && !isValid()) {
            notify_task_invalidate();
            unintall_inputs_on_links();
        }
    }

    // inline void execute(TaskEvent * ev) override {
    //     if (m_executing) {
    //         std::cerr << "The task " << m_sub_task_name << " is already in execution. It seems that you have a cycle dependency. I will not execute the task since it will result in infinite loop ..." << std::endl;
    //         return;
    //     }

    //     auto r = helper::AdvancedTimer::stepBegin(m_sub_task_name);
    //     m_executing = true;
    //     m_task_function(ev);
    //     m_executing = false;
    //     m_numberOfExecution++;
    //     helper::AdvancedTimer::stepEnd(r);
    // }

    const char * getName() const override { return m_sub_task_name; }

    const char * getHelp() const override { return m_sub_task_desc; }

    unsigned getExecId() const override { return m_exec_id; }

    unsigned long getNbExec() const override { return m_numberOfExecution; }

    bool isValid() override { return m_valid; }

    void invalidate() {
        if (isValid()) notify_task_invalidate();
        m_valid = false;
        unintall_inputs_on_links();
    }

protected:
    OWNER * m_owner;
    const char * m_sub_task_name;
    const char * m_sub_task_desc;
    InternalDataContainer m_internal_data;

    unsigned long m_numberOfExecution;
    unsigned m_exec_id;
    bool m_valid;
    bool m_executing;

    inline void checkValidity() {
        m_valid = is_requirement_met();
    }

    void notify_task_invalidate() {
        signal_task_invalidation.notify_event(this);
    }

    void notify_task_validate() {
        signal_task_validation.notify_event(this);
    }

    void init_task() {
        setExecId(owner()->getTasks().size());
        owner()->register_task(this);
    }

    void destroy_task() {
        unintall_requirements_on_links();
        unintall_inputs_on_links();
        owner()->unregister_task(this);
    }

private:
    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

}


namespace assist {

template<class... Ts>
using LocalTask=core::LocalTask<Ts...>;

}


