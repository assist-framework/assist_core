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

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/model/TaskEvent.h>

namespace assist::core {

class Base;
class TaskNode;
class LocalTask;
class BaseLink;
class BaseDataLink;
class DataContainerAccessor;
class TaskInputs;
class TaskRequirements;

class BaseSignalOut {
public:

    void addInput(const std::type_info * event_type,TaskInputs * in) {
        if (! acceptEventType(event_type)) return;

        for (unsigned i=0;i<m_inputs.size();i++)
            if (m_inputs[i] == in) return;

        m_inputs.push_back(in);
    }

    void delRequirement(const std::type_info * event_type,TaskRequirements * r) {
        if (! acceptEventType(event_type)) return;

        for (unsigned i=0;i<m_requirements.size();i++) {
            if (m_requirements[i] == r) {
                m_requirements.erase(m_requirements.begin()+i);
                break;
            }
        }
    }

    void delInput(const std::type_info * event_type,TaskInputs * in) {
        if (! acceptEventType(event_type)) return;

        for (unsigned i=0;i<m_inputs.size();i++) {
            if (m_inputs[i] == in) {
                m_inputs.erase(m_inputs.begin()+i);
                break;
            }
        }
    }

    void addRequirement(const std::type_info * event_type,TaskRequirements * r) {
        if (! acceptEventType(event_type)) return;

        for (unsigned i=0;i<m_requirements.size();i++)
            if (m_requirements[i] == r) return;

        m_requirements.push_back(r);
    }

    void add_task_on_event(const std::type_info * event_type, TaskNode * node,LocalTask* t);

    void del_task_on_event(const std::type_info * event_type, TaskNode * i,LocalTask* t);

    virtual bool acceptEventType(const std::type_info * event_type) = 0;

    const std::vector<TaskRequirements*> & getRequirementsMap() { return m_requirements; } //event linstening for input of tasks
    const std::vector<TaskInputs*> & getInputsMap() { return m_inputs; }
    const std::map<TaskNode*, std::vector<LocalTask*> > & getExecMap() { return m_tasks_exec; }

    virtual std::string getName() = 0;

protected:
    std::vector<TaskInputs*> m_inputs;
    std::vector<TaskRequirements*> m_requirements;
    std::map<TaskNode*, std::vector<LocalTask*> > m_tasks_exec;
};

class SignalHandler {
public:

    void addSignal(BaseSignalOut * s) { m_signals.insert(s); }

    void delSignal(BaseSignalOut * s) { m_signals.erase(s); }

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

    void addInput(const std::type_info * event_type, TaskInputs * i)  {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            (*it)->addInput(event_type,i);
        }
    }

    void addRequirement(const std::type_info * event_type, TaskRequirements * r)  {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            (*it)->addRequirement(event_type,r);
        }
    }

    void delInput(const std::type_info * event_type, TaskInputs * i)  {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            (*it)->delInput(event_type,i);
        }
    }

    void delRequirement(const std::type_info * event_type, TaskRequirements * r)  {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            (*it)->delRequirement(event_type,r);
        }
    }

    const std::set<BaseSignalOut*> & getSignals() { return m_signals; }

protected:
    std::set<BaseSignalOut*> m_signals;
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

    inline void notifyEvent(const TaskEvent::SPtr & ev) const {
        auto it = m_event_function.find(ev->getTypeInfo());
        if (it == m_event_function.cend()) return;
        it->second(ev.get()); // call the associated function on the event
    }

    template<class EVENT>
    inline void listen_start(SignalHandler * l, std::function<void(EVENT*)> f) {
        l->addInput(&typeid(EVENT),this);
        m_event_function[&typeid(EVENT)] = *((std::function<void(TaskEvent*)> *) &f);
    }

    template<class EVENT>
    inline void listen_stop(SignalHandler * l) {
        l->delInput(&typeid(EVENT),this);
        m_event_function.erase(&typeid(EVENT));
    }

    virtual bool accept_event(TaskEvent * ev, const Base * trigger) = 0;

protected:
    std::weak_ptr<LocalTask> m_task;
    std::map<const std::type_info *, std::function<void(TaskEvent*)> > m_event_function;
};

//This requirements are tested for each new connection/deconnection
//No task will be registered until all the requirements are met
class TaskRequirements {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskRequirements> SPtr;

    virtual std::string getClassName();

    virtual void clearLinkFromTasks(BaseLink* l) = 0;

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

    virtual void install() = 0;

    virtual void uninstall() = 0;

    virtual bool canExecute() = 0;

    inline void notifyEvent(const TaskEvent::SPtr & ev) const {
        auto it = m_event_function.find(ev->getTypeInfo());
        if (it == m_event_function.cend()) return;
        it->second(ev.get()); // call the associated function on the event
    }

    template<class EVENT>
    inline void listen_start(SignalHandler * l, std::function<void(EVENT*)> f) {
        l->addRequirement(&typeid(EVENT),this);
        m_event_function[&typeid(EVENT)] = *((std::function<void(TaskEvent*)> *) &f);
    }

    template<class EVENT>
    inline void listen_stop(SignalHandler * l) {
        l->delRequirement(&typeid(EVENT),this);
        m_event_function.erase(&typeid(EVENT));
    }

protected:
    std::weak_ptr<LocalTask> m_task;
    std::map<const std::type_info *, std::function<void(TaskEvent*)> > m_event_function;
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


class LocalTask {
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

    LocalTask(TaskNode * tn, std::string name, std::function<void(TaskEvent *)> c)
    : m_owner(tn)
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

    inline void updateValidity() {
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

    inline void execute(TaskEvent * ev) {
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

    unsigned getExecId() { return m_exec_id; }

    inline bool acceptEvent(TaskEvent * ev,const Base * trigger) {
        for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++) {
            if ((*it)->accept_event(ev,trigger)) {
                return true;
            }
        }
        return false;
    }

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

    bool isValid() { return m_valid; }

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

    void notify_task_invalidate();

    void notify_task_validate();


};

}
