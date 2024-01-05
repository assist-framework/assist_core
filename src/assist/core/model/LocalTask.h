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

#include <assist/core/model/InternalData.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/helper/XmlLoader.h>

namespace assist::core {

class Base;
class TaskNode;
class LocalTask;
class BaseLink;
class BaseDataLink;
class DataContainerAccessor;
class TaskInputs;
class TaskRequirements;
class SignalHandler;

class BaseLocalTask {
public:
    virtual void updateValidity() = 0;

    virtual void execute(TaskEvent * ev) = 0;

    virtual unsigned getExecId() const = 0;

    virtual const std::string & getName() const = 0;
};

class BaseSignalOut : public virtual Base, public InternalDataOwner {
    friend class SignalHandler;
public:


    class InitSignal {
    public:
        const std::string m_name;
        const std::string m_help;
        SignalHandler * m_owner;

        InitSignal(const std::string & name, const std::string & help, SignalHandler * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o) {}
    };


    BaseSignalOut(const InitSignal & init)
    : Base()
    , m_internalData(this)
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_exported(false)
    {}

    typedef std::shared_ptr<BaseSignalOut> SPtr;
    typedef std::weak_ptr<BaseSignalOut> WPtr;

    void add_task_on_event(const std::type_info * event_type, TaskNode * node,LocalTask* t);

    void del_task_on_event(const std::type_info * event_type, TaskNode * i,LocalTask* t);

    virtual bool acceptEventType(const std::type_info * event_type) = 0;

    const std::map<TaskNode*, std::vector<BaseLocalTask*> > & getExecMap() { return m_tasks_exec; }

    std::string getName() { return m_name; }

    void save_connection(core::helper::TreeElement::SPtr /*root*/) {}

    bool load_connection(core::helper::TreeElement::SPtr /*connection*/) { return true; }

    InternalDataContainer & internalData() override { return m_internalData; }

    //For print debug
    virtual std::set<TaskRequirements*> getRequirements() = 0;

    //For print debug
    virtual std::set<TaskInputs*> getInputs() = 0;

    SignalHandler * getOwner() { return m_owner; }

    void setExported(bool b) { m_exported = b;}

    bool isExported() { return m_exported; }

protected:
    std::map<TaskNode*, std::vector<BaseLocalTask*> > m_tasks_exec;
    InternalDataContainer m_internalData;
    SignalHandler * m_owner;
    std::string m_name;
    std::string m_help;
    bool m_exported;
};

class SignalHandler {
private:
    std::set<BaseSignalOut::SPtr> m_signals;

public:
    void unregisterOutputSignal(BaseSignalOut * s) {
//        clearLinkFromTasks(s);

        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            if ((*it).get() == s) {
                m_signals.erase(it);
                return;
            }
        }
    }

    void registerOutputSignal(BaseSignalOut * s) {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            if ((*it).get() == s) return;
        }

        if (s->getOwner()!=NULL)
            s->getOwner()->unregisterOutputSignal(s);

        m_signals.insert(std::shared_ptr<BaseSignalOut>(s,ReleaseLinkDestroy));
        s->m_owner = this;
    }

    void add_task_on_event(const std::type_info * event_type, TaskNode * i,LocalTask* t) {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            (*it)->add_task_on_event(event_type,i,t);
        }
    }

    void del_task_on_event(const std::type_info * event_type, TaskNode * i,LocalTask* t) {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            (*it)->del_task_on_event(event_type,i,t);
        }
    }

    const std::set<BaseSignalOut::SPtr> & getOutputSignals() { return m_signals; }

    inline typename BaseSignalOut::InitSignal initSignal(BaseSignalOut * , const char * name, const char * help) {
        return typename BaseSignalOut::InitSignal(name,help,this);
    }

protected:
    static void ReleaseLinkDestroy(BaseSignalOut* l) {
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

    std::string getClassName();

    virtual void clearLinkFromTasks(BaseLink* l) = 0;

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

    virtual void install() = 0;

    virtual void uninstall() = 0;

//    virtual void notify_connection(BaseConnectableLink * l) = 0;

//    virtual void notify_disconnection(BaseConnectableLink * l) = 0;

protected:
    std::weak_ptr<LocalTask> m_task;
};

//This requirements are tested for each new connection/deconnection
//No task will be registered until all the requirements are met
class TaskRequirements {
    friend class LocalTask;
public:
    typedef enum {
        NO_TEST = 0,
        REQUIREMENT_UPDATE = 1
    } TEST_REQUIREMENT;

    typedef std::shared_ptr<TaskRequirements> SPtr;

    virtual std::string getClassName();

    virtual void clearLinkFromTasks(BaseLink* l) = 0;

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

    virtual void install() = 0;

    virtual void uninstall() = 0;

    virtual bool canExecute() = 0;

protected:
    std::weak_ptr<LocalTask> m_task;
};

//Task condition are specific conditions will be tested each time before the execution of the task
class TaskCondition {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskCondition> SPtr;

    virtual std::string getClassName();

    virtual bool canExecute() = 0;

    virtual void clearLinkFromTasks(BaseLink* l) = 0;

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

protected:
    std::weak_ptr<LocalTask> m_task;
};

template<class T>
class SignalOut : public BaseSignalOut {
public:

    SignalOut(const InitSignal & init)
    : BaseSignalOut(init) {
        m_owner->registerOutputSignal(this);
    }

    virtual ~SignalOut() {
        m_owner->unregisterOutputSignal(this);
    }

    const std::type_info& getTypeInfo() const override { return typeid(T); }

    void listen_start(TaskRequirements * req, std::function<TaskRequirements::TEST_REQUIREMENT(T*)> f) {
        m_signal_requirements[req] = f;
    }

    void listen_stop(TaskRequirements * req) {
        m_signal_requirements.erase(req);
    }

    void listen_start(TaskInputs * req, std::function<void(T*)> f) {
        m_signal_inputs[req] = f;
    }

    void listen_stop(TaskInputs * req) {
        m_signal_inputs.erase(req);
    }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        T ev(args...);

        //execute requirements update
        if (m_signal_requirements.size()) {
            std::set<BaseLocalTask*> tasks;
            for (auto it=m_signal_requirements.cbegin();it!=m_signal_requirements.cend();it++) {
                if (it->second(&ev) == TaskRequirements::REQUIREMENT_UPDATE) { //if requirement need update validity
                    tasks.insert(it->first->getTask().get());
                }
            }

            //now we test the validity of tasks whth a requirement changed
            for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
                (*it)->updateValidity();
            }
        }

        //now we notify inputs
        for (auto it=m_signal_inputs.cbegin();it!=m_signal_inputs.cend();it++) {
            it->second(&ev);
        }

        //new we execute tasks
        if (m_tasks_exec.size()) {//TASKS
            //Warning !!! during execution of tasks
            //the following tasks may be uninstalled !
            auto it1=m_tasks_exec.cbegin();
            while(it1 != m_tasks_exec.cend()) {
                auto current = it1++;
                auto & task_to_execute = (*current).second;

                for (unsigned tid=0;tid<task_to_execute.size();tid++) {
                    BaseLocalTask* task = task_to_execute[tid];
//                    if (task->acceptEvent(&ev))
                        task->execute(&ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
                }
            }
        }
    }

    bool acceptEventType(const std::type_info * event_type) override {
        return event_type == &typeid(T);
    }

    //For print debug
    std::set<TaskRequirements*> getRequirements() override {
        std::set<TaskRequirements*> res;
        for (auto it=m_signal_requirements.cbegin();it!=m_signal_requirements.cend();it++) {
            res.insert(it->first);
        }
        return res;
    }

    //For print debug
    std::set<TaskInputs*> getInputs() override {
        std::set<TaskInputs*> res;
        for (auto it=m_signal_inputs.cbegin();it!=m_signal_inputs.cend();it++) {
            res.insert(it->first);
        }
        return res;
    }

private:
    std::map<TaskRequirements*,std::function<TaskRequirements::TEST_REQUIREMENT(T *)>> m_signal_requirements;
    std::map<TaskInputs*,std::function<void(T *)>> m_signal_inputs;
};


class LocalTask : public BaseLocalTask, public SignalHandler {
    friend class TaskNode;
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

        TaskConstructor & addCondition(std::shared_ptr<TaskCondition> sptr){
            sptr->m_task = m_task;
            m_task->m_conditions.push_back(sptr);
            return *this;
        }

        TaskConstructor & addInputs(std::shared_ptr<TaskInputs> sptr){
            sptr->m_task = m_task;
            m_task->m_inputs.push_back(sptr);
            return *this;
        }

        //cast operator to get the task at the end of installation
        operator LocalTask::SPtr() const { return m_task; }
    };

    SignalOut<TaskEvent_TaskInvalidation> signal_task_invalidation;
    SignalOut<TaskEvent_TaskValidation> signal_task_validation;

    LocalTask(TaskNode * tn, std::string name, std::function<void(TaskEvent *)> c)
    : signal_task_invalidation(initSignal(&signal_task_invalidation, "task_invalidation", "Signal event called at task invalidation"))
    , signal_task_validation(initSignal(&signal_task_validation, "task_validation","Signal event called at task validation"))
    , m_owner(tn)
    , m_sub_task_name(name)
    , m_task_function(c)
    , m_numberOfExecution(0)
    , m_valid(false)
    {}

    virtual ~LocalTask() {
        for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++)
            (*it)->uninstall();

    }

    TaskNode * getOwner() { return m_owner;}

    unsigned long getNumberOfExecution() const { return m_numberOfExecution; }

    const std::vector<TaskRequirements::SPtr > & getRequirements() { return m_requirements; }

    const std::vector<TaskInputs::SPtr > & getInputs() { return m_inputs; }

    const std::vector<TaskCondition::SPtr > & getConditions() { return m_conditions; }

    inline bool isRequirementMet() {
        for (unsigned i=0;i<m_requirements.size();i++)
            if (! m_requirements[i]->canExecute())
                return false;
        return true;
    }

    inline bool isConditionMet() {
        for (unsigned i=0;i<m_conditions.size();i++)
            if (! m_conditions[i]->canExecute())
                return false;
        return true;
    }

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

    void execute(TaskEvent * ev) override {
        if (isConditionMet())
            m_task_function(ev);
    }

    const std::string & getName() const { return m_sub_task_name; }

    inline void invalidate() {
        if (isValid()) {
            m_valid = false;
            notify_task_invalidate();
            unintall_inputs_on_links();
        }
    }

    void clearLinkFromTasks(BaseLink* l) {
        for (auto it=m_requirements.cbegin();it!=m_requirements.cend();it++) {
            (*it)->clearLinkFromTasks(l);
        }
        for (auto it=m_conditions.cbegin();it!=m_conditions.cend();it++) {
            (*it)->clearLinkFromTasks(l);
        }
        for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++) {
            (*it)->clearLinkFromTasks(l);
        }
    }

    unsigned getExecId() const override { return m_exec_id; }

    bool isValid() { return m_valid; }

private:
    TaskNode * m_owner;
    std::string m_sub_task_name;
    std::function<void(TaskEvent *)>     m_task_function;
    std::vector<TaskRequirements::SPtr > m_requirements;
    std::vector<TaskCondition::SPtr >    m_conditions;
    std::vector<TaskInputs::SPtr >       m_inputs;
    unsigned long m_numberOfExecution;
    unsigned m_exec_id;
    bool m_valid;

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

namespace assist {

template<class T>
using SignalOut=core::SignalOut<T>;

}
