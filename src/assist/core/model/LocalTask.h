#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>
#include <unordered_set>
#include <list>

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
class SignalHandler;

class SignalHandler : public BaseSignalHandler {
protected:
    std::set<std::shared_ptr<BaseSignalOut>> m_signals;


public:
    void unregisterOutputSignal(BaseSignalOut * s) override {
        for (auto it=m_signals.begin();it!=m_signals.end();it++) {
            if ((*it).get() == s) {
                m_signals.erase(it);
                return;
            }
        }
//        m_signals.erase(&s->getTypeInfo());
    }

    void registerOutputSignal(BaseSignalOut * s) override {
        for (auto it=m_signals.begin();it!=m_signals.end();it++) {
            if ((*it).get() == s) {
                return;
            }
        }

//        auto it = m_signals.find(&s->getTypeInfo());
//        if (it != m_signals.cend()) {
//            std::cerr << "Warning(error) : signal " << core::helper::NameDecoder::decodeFullName(s->getTypeInfo()) << " already registered " << std::endl;
//        }

        if (s->getOwner()!=NULL)
            s->getOwner()->unregisterOutputSignal(s);


        m_signals.insert(std::shared_ptr<BaseSignalOut>(s,ReleaseSignalDestroy));
        s->m_owner = this;
    }

//    void add_task_on_signal(const std::type_info * event_type, Base * i,LocalTask* t) {
//        auto it = m_signals.find(event_type);
//        if (it == m_signals.cend()) {
//            std::cerr << "Error : no signal " << core::helper::NameDecoder::decodeFullName(*event_type) << " registered " << std::endl;
//            return;
//        }

//        it->second->add_task_on_event(event_type,i,t);
//    }

//    void del_task_on_signal(const std::type_info * event_type, Base * i,LocalTask* t) {
////        auto it = m_signals.find(event_type);
////        if (it == m_signals.cend()) {
////            std::cerr << "Error : no signal " << core::helper::NameDecoder::decodeFullName(*event_type) << " registered " << std::endl;
////            return;
////        }

//        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++)
//            (*it)->del_task_on_event(event_type,i,t);
//    }

    const std::set<std::shared_ptr<BaseSignalOut>> & getOutputSignals() const { return m_signals; }

    inline InitSignalOut initSignal(BaseSignalOut * , const char * name, const char * help) {
        return InitSignalOut(name,help, this);
    }

    virtual BaseSignalOut::WPtr getOutputSignal(const std::string & name) {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return BaseSignalOut::WPtr();
    }

protected:
    static void ReleaseSignalDestroy(BaseSignalOut* l) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
        l->m_owner = NULL;
    }
};


//This class should install the task on links on which the task will listen for events
//When you install a task on a link you will need to provide the class type (see taskpolicy.h)
class TaskInputs {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskInputs> SPtr;

    virtual std::string getClassName();

    virtual void clearLinkFromTasks(BaseConnectable* l) = 0;

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

    virtual void install() = 0;

    virtual void uninstall() = 0;

protected:
    std::weak_ptr<LocalTask> m_task;
};


//This requirements are tested for each new connection/deconnection
//No task will be registered until all the requirements are met
class TaskRequirements {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskRequirements> SPtr;

    virtual std::string getClassName();

    virtual void clearLinkFromTasks(BaseConnectable* l) = 0;

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

    virtual void install() = 0;

    virtual void uninstall() = 0;

    virtual bool canExecute() = 0;

protected:
    std::weak_ptr<LocalTask> m_task;
};

////Task condition are specific conditions will be tested each time before the execution of the task
//class TaskCondition {
//    friend class LocalTask;
//public:
//    typedef std::shared_ptr<TaskCondition> SPtr;

//    virtual std::string getClassName();

//    virtual bool canExecute() = 0;

//    virtual void clearLinkFromTasks(BaseConnectable* l) = 0;

//    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

//protected:
//    std::weak_ptr<LocalTask> m_task;
//};



class LocalTask : public BaseLocalTask, public SignalHandler {
public:

    typedef std::shared_ptr<LocalTask> SPtr;

    struct TaskConstructor {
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

//        TaskConstructor & addCondition(std::shared_ptr<TaskCondition> sptr){
//            sptr->m_task = m_task;
//            m_task->m_conditions.push_back(sptr);
//            return *this;
//        }

        TaskConstructor & addInputs(std::shared_ptr<TaskInputs> sptr){
            sptr->m_task = m_task;
            m_task->m_inputs.push_back(sptr);
            return *this;
        }

        //cast operator to get the task at the end of installation
        operator LocalTask::SPtr() const { return m_task; }
    };

    class TaskContainer : public virtual Base, public virtual SignalHandler {
    public:
        SignalOut<TaskEvent_Connection> signal_connection;
        SignalOut<TaskEvent_Disconnection> signal_disconnection;


        TaskContainer()
        : signal_connection(initSignal(&signal_connection,"connection","Signal event called at connection"))
        , signal_disconnection(initSignal(&signal_disconnection, "disconnection","Signal event called at connection"))
        {}

        LocalTask::TaskConstructor installTask(const std::string & sub_name, std::function<void(TaskEvent *)> f) {
            LocalTask::SPtr t = LocalTask::SPtr(new LocalTask(this, sub_name, f)); //it is put in a shared point no delete
            t->setExecId(m_tasks.size());
            m_tasks.push_back(t);
            return LocalTask::TaskConstructor(t);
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
    protected:
        std::vector<std::shared_ptr<LocalTask> > m_tasks;

    };

    SignalOut<TaskEvent_TaskInvalidation> signal_task_invalidation;
    SignalOut<TaskEvent_TaskValidation> signal_task_validation;

    LocalTask(TaskContainer * tn, std::string name, std::function<void(TaskEvent *)> c)
    : signal_task_invalidation(initSignal(&signal_task_invalidation,  "task_invalidation", "Signal event called at task invalidation"))
    , signal_task_validation(initSignal(&signal_task_validation, "task_validation","Signal event called at task validation"))
    , m_owner(tn)
    , m_sub_task_name(name)
    , m_task_function(c)
    , m_numberOfExecution(0)
    , m_valid(false)
    , m_executing(false)
    {}

    virtual ~LocalTask() {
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
        if (m_executing) {
            std::cerr << "The task " << m_sub_task_name.c_str() << " is already in execution. It seems that you have a cycle dependency. I will not execute the task since it will result in infinite loop ..." << std::endl;
            return;
        }

//        if (isConditionMet()) {
            auto r = helper::AdvancedTimer::stepBegin(m_sub_task_name.c_str());
            m_executing = true;
            m_task_function(ev);
            m_executing = false;
            m_numberOfExecution++;
            helper::AdvancedTimer::stepEnd(r);
//        }
    }

    const std::string & getName() const { return m_sub_task_name; }

    inline void invalidate() {
        if (isValid()) {
            m_valid = false;
            notify_task_invalidate();
            unintall_inputs_on_links();
        }
    }

    void clearLinkFromTasks(BaseConnectable* l) {
        for (auto it=m_requirements.cbegin();it!=m_requirements.cend();it++) {
            (*it)->clearLinkFromTasks(l);
        }
//        for (auto it=m_conditions.cbegin();it!=m_conditions.cend();it++) {
//            (*it)->clearLinkFromTasks(l);
//        }
        for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++) {
            (*it)->clearLinkFromTasks(l);
        }
    }

    unsigned getExecId() const override { return m_exec_id; }

    unsigned long getNbExec() const override { return m_numberOfExecution; }

    bool isValid() { return m_valid; }

private:
    TaskContainer * m_owner;
    std::string m_sub_task_name;
    std::function<void(TaskEvent *)>     m_task_function;
    std::vector<TaskRequirements::SPtr > m_requirements;
//    std::vector<TaskCondition::SPtr >    m_conditions;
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


};

}


