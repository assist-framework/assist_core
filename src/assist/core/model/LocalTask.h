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

//Small structure to trigger task on events
struct ExecutionKey {
    const std::type_info & type;

    ExecutionKey(const std::type_info & id)
    : type(id) {}

    template<class T>
    static inline ExecutionKey create() { return ExecutionKey(typeid(T)); }

    static inline ExecutionKey create(const std::type_info & id) { return ExecutionKey(id); }

    bool operator< (const ExecutionKey& lhs) const {
        return type.hash_code() < lhs.type.hash_code();
    }
};

class TaskInputs;
class TaskRequirements;


class EventListener {
public:

    virtual void addInput(ExecutionKey , TaskInputs *) = 0;

    virtual void addRequirement(ExecutionKey , TaskRequirements *) = 0;

    virtual void delInput(ExecutionKey , TaskInputs *) = 0;

    virtual void delRequirement(ExecutionKey , TaskRequirements *) = 0;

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
    inline void listen_start(EventListener * l, std::function<void(EVENT*)> f) {
        auto key = ExecutionKey::create(typeid(EVENT));
        l->addInput(key,this);
        m_event_function[key] = *((std::function<void(TaskEvent*)> *) &f);
    }

    template<class EVENT>
    inline void listen_stop(EventListener * l) {
        auto key = ExecutionKey::create(typeid(EVENT));
        l->delInput(key,this);
        m_event_function.erase(key);
    }

    virtual bool accept_event(TaskEvent * ev,const Base * trigger_object) = 0;

protected:
    std::weak_ptr<LocalTask> m_task;
    std::map<ExecutionKey, std::function<void(TaskEvent*)> > m_event_function;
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
    inline void listen_start(EventListener * l, std::function<void(EVENT*)> f) {
        auto key = ExecutionKey::create(typeid(EVENT));
        l->addRequirement(key,this);
        m_event_function[key] = *((std::function<void(TaskEvent*)> *) &f);
    }

    template<class EVENT>
    inline void listen_stop(EventListener * l) {
        auto key = ExecutionKey::create(typeid(EVENT));
        l->delRequirement(key,this);
        m_event_function.erase(key);
    }

protected:
    std::weak_ptr<LocalTask> m_task;
    std::map<ExecutionKey, std::function<void(TaskEvent*)> > m_event_function;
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

//        template<class P,class... ARGS>
//        TaskConstructor & addRequirements(ARGS... args){
//            return addRequirements(std::shared_ptr<TaskRequirements>(new P(args...)));
//        }

//        template<class P>
//        TaskConstructor & addRequirements(){
//            return addRequirements(std::shared_ptr<TaskRequirements>(new P()));
//        }

//        template<class P>
//        TaskConstructor & addRequirements(const std::list<BaseLink*> & list){
//            return addRequirements(std::shared_ptr<TaskRequirements>(new P(list)));
//        }

        TaskConstructor & addRequirements(std::shared_ptr<TaskRequirements> sptr){
            sptr->m_task = m_task;
            sptr->install();
            m_task->m_requirements.push_back(sptr);
            return *this;
        }

//        template<class P,class... ARGS>
//        TaskConstructor & addCondition(ARGS... args){
//            return addCondition(std::shared_ptr<TaskCondition>(new P(args...)));
//        }

//        template<class P>
//        TaskConstructor & addCondition(){
//            return addCondition(std::shared_ptr<TaskCondition>(new P()));
//        }

//        template<class P>
//        TaskConstructor addCondition(const std::list<BaseLink*> & list){
//            return addCondition(std::shared_ptr<TaskCondition>(new P(list)));
//        }

        TaskConstructor & addCondition(std::shared_ptr<TaskCondition> sptr){
            sptr->m_task = m_task;
            m_task->m_conditions.push_back(sptr);
            return *this;
        }

//        template<class P>
//        TaskConstructor & addInputs(){
//            return addInputs(std::shared_ptr<TaskInputs>(new P()));
//        }

//        template<class P,class... ARGS>
//        TaskConstructor & addInputs(ARGS... args){
//            return addInputs(std::shared_ptr<TaskInputs>(new P(args...)));
//        }

//        template<class P>
//        TaskConstructor & addInputs(const std::list<DataContainerAccessor*> & list){
//            return addInputs(std::shared_ptr<TaskInputs>(new P(list)));
//        }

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

//    inline void checkRequirements(const TaskEvent::SPtr & ev) {
//        //notify all the requirement of the current event
//        for (unsigned i=0;i<m_requirements.size();i++) {
//            //First try to see if the requirement listen for this event
//            auto it = m_requirements[i]->m_event_function.find(ev->getTypeInfo());
//            if (it != m_requirements[i]->m_event_function.cend())
//                it->second(ev.get());
//        }

//        updateValidity();
//    }

//    inline void notifyInput(const TaskEvent::SPtr & ev) {
        //notify all the input of the current event
//        for (unsigned i=0;i<m_requirements.size();i++) {
//            m_requirements[i]->notifyEvent(ev);
//        }

//        updateValidity();
//    }


    inline void updateValidity() {
        bool prev_valid = isValid();

        checkValidity();

        if (!prev_valid && isValid()) {
            intall_inputs_on_links();
            notifyOwner(TaskEvent_TaskValidation::create(this));
        } else if (prev_valid && !isValid()) {
            notifyOwner(TaskEvent_TaskInvalidation::create(this));
            unintall_inputs_on_links();
        }
    }

    inline void execute(TaskEvent * ev,const Base * trigger_object) {
        if (! acceptEvent(ev,trigger_object))
            return;

        if (isConditionMet())
            m_task_function(ev);
    }

    const std::string & getName() const { return m_sub_task_name; }

//    inline void notify_connection(BaseLink * l) {
//        for (unsigned i=0;i<m_requirements.size();i++) {
//            m_requirements[i]->notify_connection(l);
//        }

//        checkRequirements();
//    }

//    inline void notify_disconnection(BaseLink * l) {
//        for (unsigned i=0;i<m_requirements.size();i++) {
//            m_requirements[i]->notify_disconnection(l);
//        }

//        checkRequirements();
//    }

    inline void invalidate() {
        if (isValid()) {
            m_valid = false;
            notifyOwner(TaskEvent_TaskInvalidation::create(this));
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

    inline bool acceptEvent(TaskEvent * ev,const Base * trigger_object) {
        for (auto it=m_inputs.cbegin();it!=m_inputs.cend();it++) {
            if ((*it)->accept_event(ev,trigger_object)) {
                return true;
            }
        }
        return false;
    }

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

    void notifyOwner(const TaskEvent::SPtr & ev);

};

}
