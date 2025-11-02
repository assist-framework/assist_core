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
class TaskRequirements;

// //This class should install the task on links on which the task will listen for events
// //When you install a task on a link you will need to provide the class type (see taskpolicy.h)
// class TaskInputs {
//     friend class LocalTask;
// public:
//     typedef std::shared_ptr<TaskInputs> SPtr;

//     virtual std::string getClassName();

//     inline LocalTask*  getTask() { return m_task; }

//     virtual void install() = 0;

//     virtual void uninstall() = 0;

//     virtual std::string toString() = 0;

// protected:
//     LocalTask * m_task;
// };


//This requirements are tested for each new connection/deconnection
//No task will be registered until all the requirements are met
class TaskRequirements {
public:

    TaskRequirements()
    : m_task(NULL) {}

    typedef std::shared_ptr<TaskRequirements> SPtr;

    virtual std::string getClassName();

    inline BaseLocalTask * getTask() { return m_task; }

    virtual bool canExecute() = 0;

    virtual std::string toString() = 0;

    void setTask(BaseLocalTask * t) { m_task = t; }
protected:
    BaseLocalTask * m_task;
};

// Classe locale avec variadic template
template <typename... Ts>
class LocalTask : public virtual Ts... { // héritage multiple sur le pack Ts
    friend class TaskConstructor;
    friend class TaskContainer;
    friend class BaseAllocator;
public:

    using ThisType = LocalTask<Ts...>; // alias propre et générique
    using LocalTaskType = ThisType;    // alias alternatif si tu veux garder le nom "LocalTask"

    class TaskConstructor {
    public:
        TaskConstructor(LocalTask * t)
        : m_task(t) {
            t->invalidate();
        }

        //At the end of construction we need to install task that have no requirements
        virtual ~TaskConstructor() {
            m_task->updateValidity();
        }

        const TaskConstructor & addRequirements(std::shared_ptr<TaskRequirements> sptr) const {
            m_task->doAddRequirements(sptr);
            return *this;
        }

    private:
        LocalTask * m_task;
    };

    Signal<TaskEvent_TaskInvalidation> signal_task_invalidation;
    Signal<TaskEvent_TaskValidation> signal_task_validation;

    LocalTask(const BaseInitTask & init)
    : m_owner(init.m_owner)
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

    TaskContainer * getOwner() { return m_owner;}

    unsigned long getNumberOfExecution() const { return m_numberOfExecution; }

    const std::vector<TaskRequirements::SPtr > & getRequirements() override { return m_requirements; }

    inline bool isRequirementMet() {
        for (unsigned i=0;i<m_requirements.size();i++)
            if (! m_requirements[i]->canExecute())
                return false;
        return true;
    }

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

    const char * getHelp() const override { return m_help; }

    unsigned getExecId() const override { return m_exec_id; }

    unsigned long getNbExec() const override { return m_numberOfExecution; }

    bool isValid() { return m_valid; }

    const char * getDescription() { return m_sub_task_desc; }

    inline const TaskConstructor addRequirements(std::shared_ptr<TaskRequirements> sptr) {
        doAddRequirements(sptr);
        return TaskConstructor(this);
    }

    void invalidate() override {
        if (isValid()) notify_task_invalidate();
        m_valid = false;
        unintall_inputs_on_links();
    }

private:
    TaskContainer * m_owner;
    const char * m_sub_task_name;
    const char * m_sub_task_desc;
    const char * m_help;
    std::vector<TaskRequirements::SPtr > m_requirements;
    InternalDataContainer m_internal_data;

    unsigned long m_numberOfExecution;
    unsigned m_exec_id;
    bool m_valid;
    bool m_executing;

    inline void checkValidity() {
        for (unsigned i=0;i<m_requirements.size();i++) {
            if (! m_requirements[i]->canExecute()) {
                m_valid = false;
                return;
            }
        }

        m_valid = true;
        return;
    }

    void doAddRequirements(std::shared_ptr<TaskRequirements> r){
        r->setTask(this);
        m_requirements.push_back(r);
    }
    inline void intall_inputs_on_links() {
#ifdef NOINPUT
        for (unsigned i=0;i<m_inputs.size();i++) {
            m_inputs[i]->install();
        }
#endif
    }

    inline void unintall_inputs_on_links() {
#ifdef NOINPUT
        for (unsigned i=0;i<getInputs().size();i++) {
            m_inputs[i]->uninstall();
        }
#endif
    }
    void notify_task_invalidate() {
        signal_task_invalidation.notify_event(this);
    }

    void notify_task_validate() {
        signal_task_validation.notify_event(this);
    }

    void init_task() {
        setExecId(m_owner->getTasks().size());
        m_owner->register_task(this);
    }

    void destroy_task() {
        unintall_inputs_on_links();

#ifdef NOINPUT
        for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++)
            (*it)->uninstall();
#endif
        m_owner->unregister_task(this);
    }

private:
    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

}


namespace assist {

template<class... Ts>
using LocalTask=core::LocalTask<Ts...>;

}


