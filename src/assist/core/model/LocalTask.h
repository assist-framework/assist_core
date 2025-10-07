#pragma once

#include <string>
#include <iostream>
#include <cmath>
#include <iostream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/links/Signals.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/TaskEvent.h>

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {

class Base;
class TaskNode;
class LocalTask;
class BaseLink;
class TaskInputs;
class TaskRequirements;

//This class should install the task on links on which the task will listen for events
//When you install a task on a link you will need to provide the class type (see taskpolicy.h)
class TaskInputs {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskInputs> SPtr;

    virtual std::string getClassName();

    inline LocalTask*  getTask() { return m_task; }

    virtual void install() = 0;

    virtual void uninstall() = 0;

    virtual std::string toString() = 0;

protected:
    LocalTask * m_task;
};


//This requirements are tested for each new connection/deconnection
//No task will be registered until all the requirements are met
class TaskRequirements {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskRequirements> SPtr;

    virtual std::string getClassName();

    inline LocalTask * getTask() { return m_task; }

    virtual void install() = 0;

    virtual void uninstall() = 0;

    virtual bool canExecute() = 0;

    virtual std::string toString() = 0;

protected:
    LocalTask * m_task;
};

class TaskContainer;

class LocalTask : public BaseLocalTask {
    friend class TaskConstructor;
    friend class TaskContainer;
    friend class BaseAllocator;
public:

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

        const TaskConstructor & addInputs(std::shared_ptr<TaskInputs> sptr) const {
            m_task->doAddInputs(sptr);
            return *this;
        }

        operator LocalTask *() const {
            return m_task;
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
    , m_task_function(init.function)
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

    const std::vector<TaskRequirements::SPtr > & getRequirements() { return m_requirements; }

    const std::vector<TaskInputs::SPtr > & getInputs() { return m_inputs; }

//    const std::vector<TaskCondition::SPtr > & getConditions() { return m_conditions; }

    inline bool isRequirementMet() {
        for (unsigned i=0;i<m_requirements.size();i++)
            if (! m_requirements[i]->canExecute())
                return false;
        return true;
    }

    void setExecId(unsigned i) {
        m_exec_id = i;
    }

//    inline bool isConditionMet() {
//        for (unsigned i=0;i<m_conditions.size();i++)
//            if (! m_conditions[i]->canExecute())
//                return false;
//        return true;
//    }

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

    inline void execute(TaskEvent * ev) override {
        if (m_executing) {
            std::cerr << "The task " << m_sub_task_name << " is already in execution. It seems that you have a cycle dependency. I will not execute the task since it will result in infinite loop ..." << std::endl;
            return;
        }

        auto r = helper::AdvancedTimer::stepBegin(m_sub_task_name);
        m_executing = true;
        m_task_function(ev);
        m_executing = false;
        m_numberOfExecution++;
        helper::AdvancedTimer::stepEnd(r);
    }

    const char * getName() const override { return m_sub_task_name; }

    unsigned getExecId() const override { return m_exec_id; }

    unsigned long getNbExec() const override { return m_numberOfExecution; }

    bool isValid() { return m_valid; }

    const char * getDescription() { return m_sub_task_desc; }

    inline const TaskConstructor addRequirements(std::shared_ptr<TaskRequirements> sptr) {
        doAddRequirements(sptr);
        return TaskConstructor(this);
    }

    inline const TaskConstructor addInputs(std::shared_ptr<TaskInputs> sptr){
        doAddInputs(sptr);
        return TaskConstructor(this);
    }

    inline void invalidate() {
        if (isValid()) notify_task_invalidate();
        m_valid = false;
        unintall_inputs_on_links();
    }

private:
    TaskContainer * m_owner;
    const char * m_sub_task_name;
    const char * m_sub_task_desc;
    std::function<void(TaskEvent *)>     m_task_function;
    std::vector<TaskRequirements::SPtr > m_requirements;
    std::vector<TaskInputs::SPtr >       m_inputs;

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
        r->m_task = this;
        r->install();
        m_requirements.push_back(r);
    }

    void doAddInputs(std::shared_ptr<TaskInputs> i){
        i->m_task = this;
        m_inputs.push_back(i);
    }

    inline void intall_inputs_on_links() {
        for (unsigned i=0;i<m_inputs.size();i++) {
            m_inputs[i]->install();
        }
    }

    inline void unintall_inputs_on_links() {
        for (unsigned i=0;i<getInputs().size();i++) {
            m_inputs[i]->uninstall();
        }
    }

    void notify_task_invalidate() {
        signal_task_invalidation.notify_event(this);
    }

    void notify_task_validate() {
        signal_task_validation.notify_event(this);
    }

    inline void init_task();

    inline void destroy_task();

private:
    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

class TaskContainer : public virtual Base, public virtual Initializer {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskContainer> SPtr;

    virtual ~TaskContainer() {
        for (unsigned i=0;i<m_tasks.size();i++) {
            m_tasks[i]->invalidate();
        }
    }

    //Deprecated !!!
    LocalTask::TaskConstructor installTask(const char * sub_name, const char * desc, std::function<void(TaskEvent *)> f) {
        std::shared_ptr<LocalTask> task(new LocalTask(BaseInitTask{sub_name, desc, f, this})); //it is put in a shared point no delete

        m_dynamic_task.push_back(task);

        return LocalTask::TaskConstructor(task.get());
    }

    //Deprecated !!!
    LocalTask::TaskConstructor installTask(const char * sub_name, std::function<void(TaskEvent *)> f) {
        return installTask(sub_name,"TODO description",f);
    }

    void uninstallTask(LocalTask* t) {
        for (int i=m_tasks.size()-1;i>=0;i--) {
            if (m_tasks[i] == t) {
                m_tasks.erase(m_tasks.cbegin()+i);

                //rebuild exec id
                //removing tasks perserve sorting.
                //Therefore it's not necessary to resort tasks in links
                for (unsigned j=0;j<m_tasks.size();j++) {
                    m_tasks[i]->setExecId(j);
                }

                //uninstall task from links
                t->invalidate();
            }
        }
    }

    const std::vector<LocalTask*> & getTasks() const { return m_tasks; }

protected:
    std::vector<LocalTask*> m_tasks;
    std::vector<std::shared_ptr<LocalTask> > m_dynamic_task;

};


void LocalTask::init_task() {
    setExecId(m_owner->m_tasks.size());
    m_owner->m_tasks.push_back(this);
}

void LocalTask::destroy_task() {
    unintall_inputs_on_links();
    for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++)
        (*it)->uninstall();


    // std::cout << "delete_Params_callback" << std::endl;
    for (auto it = m_owner->m_tasks.cbegin(); it != m_owner->m_tasks.cend(); ++it) {
        if (*it == this) {
            m_owner->m_tasks.erase(it);
            return;
        }
    }
}

}


namespace assist {

using LocalTask=core::LocalTask;

}


