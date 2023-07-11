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

#include <assist/core/model/TaskEvent.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {

class TaskNode;
class LocalTask;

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

//This class should install the task on links on which the task will listen for events
//When you install a task on a link you will need to provide the class type (see taskpolicy.h)
class TaskInputs {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskInputs> SPtr;

    std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));}

    virtual void install() = 0;

    virtual void uninstall() = 0;

    virtual void clearLinkFromTasks(BaseLink* l) = 0;

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

protected:
    std::weak_ptr<LocalTask> m_task;
};

//This requirements are tested for each new connection/deconnection
//No task will be registered until all the requirements are met
class TaskRequirements {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskRequirements> SPtr;

    virtual std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));}

    virtual bool canExecute() = 0;

    virtual void notify_connection(BaseLink *) = 0;

    virtual void notify_disconnection(BaseLink *) = 0;

    virtual void clearLinkFromTasks(BaseLink* l) = 0;

    inline std::shared_ptr<LocalTask> getTask() { return m_task.lock(); }

protected:
    std::weak_ptr<LocalTask> m_task;
};

//Task condition are specific conditions will be tested each time before the execution of the task
class TaskCondition {
    friend class LocalTask;
public:
    typedef std::shared_ptr<TaskCondition> SPtr;

    virtual std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));}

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

        template<class P,class... ARGS>
        TaskConstructor addRequirements(ARGS... args){
            return addRequirements(std::shared_ptr<TaskRequirements>(new P(args...)));
        }

        template<class P>
        TaskConstructor addRequirements(){
            return addRequirements(std::shared_ptr<TaskRequirements>(new P()));
        }

        template<class P>
        TaskConstructor addRequirements(const std::list<BaseLink*> & list){
            return addRequirements(std::shared_ptr<TaskRequirements>(new P(list)));
        }

        TaskConstructor addRequirements(std::shared_ptr<TaskRequirements> sptr){
//            m_task->install_requirement(sptr);
            sptr->m_task = m_task;
            m_task->m_requirements.push_back(sptr);
            return *this;
        }

        template<class P,class... ARGS>
        TaskConstructor addCondition(ARGS... args){
            return addCondition(std::shared_ptr<TaskCondition>(new P(args...)));
        }

        template<class P>
        TaskConstructor addCondition(){
            return addCondition(std::shared_ptr<TaskCondition>(new P()));
        }

        template<class P>
        TaskConstructor addCondition(const std::list<BaseLink*> & list){
            return addCondition(std::shared_ptr<TaskCondition>(new P(list)));
        }

        TaskConstructor addCondition(std::shared_ptr<TaskCondition> sptr){
            sptr->m_task = m_task;
            m_task->m_conditions.push_back(sptr);
            return *this;
        }

        template<class P,class... ARGS>
        TaskConstructor addInputs(ARGS... args){
            return addInputs(std::shared_ptr<TaskInputs>(new P(args...)));
        }

        template<class P>
        TaskConstructor addInputs(const std::list<BaseLink*> & list){
            return addInputs(std::shared_ptr<TaskInputs>(new P(list)));
        }

        TaskConstructor addInputs(std::shared_ptr<TaskInputs> sptr){
            sptr->m_task = m_task;
            m_task->m_inputs.push_back(sptr);
            return *this;
        }
    };


/*
        void execute() {
            if (!m_requirementsMet) return;

            forceExecute();
        }

        void notify_link_force(TaskEvent::UPtr& e,const BaseLink * l)
        {
            for (unsigned i=0;i<m_inputs.size();i++) {
                if (m_inputs[i]->canExecute(e,l)) {
                    forceExecute();
                    return; // the policy is ok !
                }
            }
        }

        void forceExecute() {
    //        std::string task_name = m_sub_task_name;
    //        if (! m_sub_task_name.empty()) ;

            helper::AdvancedTimer::stepBegin(m_sub_task_name);
            m_callback();
            helper::AdvancedTimer::stepEnd(m_sub_task_name);
            ++m_numberOfExecution;
        }

    //    void registerTaskLink(BaseLink* l, LocalTask::SPtr task);

    //    void registerRequirementsLink(BaseLink* l, LocalTask::SPtr task);


        void notify_link(TaskEvent::UPtr& e,const BaseLink * l)
        {
            for (const auto& in : m_inputs)
            {
                if (in->canExecute(e,l))
                {
                    execute();
                    return; // the policy is ok !
                }
            }
        }

        bool inline testRequirements(TaskEvent::UPtr& e,const BaseLink * )
        {
            if((m_requirementsMet && testEventType<TaskEvent_Disconnection,TaskEvent_TaskInvalidation,TaskEvent_DataInvalidation>(e)) || !m_requirementsMet)
            {
                m_requirementsMet = true;
                for (const auto & requirement : m_requirements)
                {
                    m_requirementsMet &= requirement->canExecute(this);
                }
            }
            return m_requirementsMet;
        }
        */


    LocalTask(TaskNode * tn, std::string name, std::function<void(TaskEvent::SPtr)> c)
    : m_owner(tn)
    , m_sub_task_name(name)
    , m_task_function(c)
    , m_numberOfExecution(0)
    , m_valid(false)
    {}

    TaskNode * getOwner() { return m_owner;}

    unsigned long getNumberOfExecution() const { return m_numberOfExecution; }

    const std::vector<TaskRequirements::SPtr > & getRequirements() { return m_requirements; }

    const std::vector<TaskInputs::SPtr > & getInputs() { return m_inputs; }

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

    inline void execute(TaskEvent::SPtr ev) {
        if (isConditionMet())
            m_task_function(ev);
    }

    const std::string & getName() const { return m_sub_task_name; }

    inline void uninstall() {
        unintall_tasks_on_links();
    }

    inline void notify_connection(BaseLink * l) {
        for (unsigned i=0;i<m_requirements.size();i++) {
            m_requirements[i]->notify_connection(l);
        }

        if (checkRequirements()) intall_tasks_on_links();
        else unintall_tasks_on_links();
    }

    inline void notify_disconnection(BaseLink * l) {
        for (unsigned i=0;i<m_requirements.size();i++) {
            m_requirements[i]->notify_disconnection(l);
        }

        if (checkRequirements()) intall_tasks_on_links();
        else unintall_tasks_on_links();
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

    bool isValid() { return m_valid; }

private:
    TaskNode * m_owner;
    std::string m_sub_task_name;
    std::function<void(TaskEvent::SPtr)> m_task_function;
    std::vector<TaskRequirements::SPtr > m_requirements;
    std::vector<TaskCondition::SPtr >    m_conditions;
    std::vector<TaskInputs::SPtr >       m_inputs;
    unsigned long m_numberOfExecution;
    unsigned m_exec_id;
    bool m_valid;

    inline bool checkRequirements() {
        for (unsigned i=0;i<getRequirements().size();i++) {
            auto & r = getRequirements()[i];
            if (! r->canExecute()) {
                m_valid = false;
                return false;
            }
        }
        m_valid = true;
        return true;
    }

    inline void intall_tasks_on_links() {
        for (unsigned i=0;i<m_inputs.size();i++) {
            m_inputs[i]->install();
        }
    }

    inline void unintall_tasks_on_links() {
        for (unsigned i=0;i<getInputs().size();i++) {
            m_inputs[i]->uninstall();
        }
    }

//    inline void install_requirement(TaskRequirements::SPtr r) {
//        auto This = m_wptr_on_this.lock();
//        if (! This) return;

//        r->install(This);
//        m_requirements.push_back(r);
//    }
};

}
