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
class TaskInputs : public DeleteListener {
    friend class TaskConstructor;
public:
    typedef std::shared_ptr<TaskInputs> SPtr;

    virtual std::string getClassName();

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

    virtual void install() = 0;

    virtual void uninstall() = 0;

    virtual std::string toString() = 0;

protected:
    std::weak_ptr<LocalTask> m_task;
};


//This requirements are tested for each new connection/deconnection
//No task will be registered until all the requirements are met
class TaskRequirements : public DeleteListener {
    friend class TaskConstructor;
public:
    typedef std::shared_ptr<TaskRequirements> SPtr;

    virtual std::string getClassName();

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

    virtual void install() = 0;

    virtual void uninstall() = 0;

    virtual bool canExecute() = 0;

    virtual std::string toString() = 0;

protected:
    std::weak_ptr<LocalTask> m_task;
};

class TaskContainer;

class LocalTask : public BaseLocalTask, public BaseSignalHandler {
    friend class TaskConstructor;
    friend class TaskContainer;
public:

    typedef std::shared_ptr<LocalTask> SPtr;

    SignalOut<TaskEvent_TaskInvalidation> signal_task_invalidation;
    SignalOut<TaskEvent_TaskValidation> signal_task_validation;

    LocalTask(TaskContainer * tn, const char * name, const char * desc, std::function<void(TaskEvent *)> c)
    : BaseSignalHandler()
    , signal_task_invalidation(initSignal(&signal_task_invalidation,  "task_invalidation", "Signal event called at task invalidation"))
    , signal_task_validation(initSignal(&signal_task_validation, "task_validation","Signal event called at task validation"))
    , m_owner(tn)
    , m_sub_task_name(name)
    , m_sub_task_desc(desc)
    , m_task_function(c)
    , m_numberOfExecution(0)
    , m_valid(false)
    , m_executing(false)
    , m_initialized(false)
    {}

    virtual ~LocalTask() {
        unintall_inputs_on_links();
        for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++)
            (*it)->uninstall();
    }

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
        if (!m_initialized) return;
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

    inline void invalidate() {
        if (isValid()) {
            m_valid = false;
            notify_task_invalidate();
            unintall_inputs_on_links();
        }
    }

    unsigned getExecId() const override { return m_exec_id; }

    unsigned long getNbExec() const override { return m_numberOfExecution; }

    bool isValid() { return m_valid; }

    void add_validation_callback(std::function<void()> f) { m_validation_callback.push_back(f); }

    void add_invalidation_callback(std::function<void()> f) { m_invalidation_callback.push_back(f); }

    void addRequirements(TaskRequirements::SPtr i) { m_requirements.push_back(i); }

    void addInput(TaskInputs::SPtr i) { m_inputs.push_back(i); }

    const char * getDescription() { return m_sub_task_desc; }

private:
    TaskContainer * m_owner;
    const char * m_sub_task_name;
    const char * m_sub_task_desc;
    std::function<void(TaskEvent *)>     m_task_function;
    std::vector<TaskRequirements::SPtr > m_requirements;
    std::vector<TaskInputs::SPtr >       m_inputs;

    std::vector<std::function<void()> >  m_validation_callback;
    std::vector<std::function<void()> >  m_invalidation_callback;

    unsigned long m_numberOfExecution;
    unsigned m_exec_id;
    bool m_valid;
    bool m_executing;
    bool m_initialized;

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
        if (!m_initialized) return;
        for (unsigned i=0;i<m_invalidation_callback.size();i++) {
            m_invalidation_callback[i]();
        }
        signal_task_invalidation.notify_event(this);
    }

    void notify_task_validate() {
        if (!m_initialized) return;
        for (unsigned i=0;i<m_validation_callback.size();i++) {
            m_validation_callback[i]();
        }
        signal_task_validation.notify_event(this);
    }



};

class TaskConstructor {
public:
    LocalTask::SPtr m_task;

    TaskConstructor(LocalTask::SPtr t) : m_task(t) {}

    //At the end of construction we need to install task that have no requirements
    virtual ~TaskConstructor() {
        m_task->updateValidity();
    }

    TaskConstructor & addRequirements(std::shared_ptr<TaskRequirements> sptr){
        sptr->m_task = m_task;
        sptr->install();
        m_task->m_requirements.push_back(sptr);
        return *this;
    }

    TaskConstructor & addInputs(std::shared_ptr<TaskInputs> sptr){
        sptr->m_task = m_task;
        m_task->m_inputs.push_back(sptr);
        return *this;
    }

    TaskConstructor & on_validation(std::function<void()> f) {
        m_task->add_validation_callback(f);
        return *this;
    }

    TaskConstructor & on_invalidation(std::function<void()> f) {
        m_task->add_invalidation_callback(f);
        return *this;
    }

    //cast operator to get the task at the end of installation
    operator LocalTask::SPtr() const { return m_task; }
};


class TaskContainer : public virtual Base, public virtual BaseSignalHandler {
public:
    typedef std::shared_ptr<TaskContainer> SPtr;

    SignalOut<TaskEvent_Connection> signal_connection;
    SignalOut<TaskEvent_Disconnection> signal_disconnection;

    TaskContainer()
    : BaseSignalHandler()
    , signal_connection(initSignal(&signal_connection,"connection","Signal event called at connection"))
    , signal_disconnection(initSignal(&signal_disconnection, "disconnection","Signal event called at connection"))
    {}

    virtual ~TaskContainer() {
        for (unsigned i=0;i<m_tasks.size();i++) {
            m_tasks[i]->invalidate();
        }
    }

    const std::string getPath() const override { return getName(); }

    TaskConstructor installTask(const char * sub_name, const char * desc, std::function<void(TaskEvent *)> f) {
        LocalTask::SPtr t = LocalTask::SPtr(new LocalTask(this, sub_name, desc, f)); //it is put in a shared point no delete
        t->setExecId(m_tasks.size());
        m_tasks.push_back(t);
        return TaskConstructor(t);
    }

    //Deprecated !!!
    TaskConstructor installTask(const char * sub_name, std::function<void(TaskEvent *)> f) {
        return installTask(sub_name,"TODO description",f);
    }

    void uninstallTask(LocalTask::SPtr t) {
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

    const std::vector<LocalTask::SPtr> & getTasks() const { return m_tasks; }

    inline void initTasks() const {
        for (unsigned i=0;i<m_tasks.size();i++) {
            m_tasks[i]->m_initialized = true;
        }
    }

protected:
    std::vector<std::shared_ptr<LocalTask> > m_tasks;

};

}


