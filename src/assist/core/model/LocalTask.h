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


class TaskInputs {
public:
    typedef std::shared_ptr<TaskInputs> SPtr;

//    explicit TaskInputs(const std::list<BaseLink*>& inputs) : m_inputs(inputs) {}

    std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));}

    virtual void install(std::shared_ptr<LocalTask> ) = 0;

    virtual void uninstall(std::shared_ptr<LocalTask> ) = 0;

//    virtual bool canExecute(TaskEvent::SPtr& /*ev*/,const BaseLink * /*l*/ ) = 0;

//    void removeInput(BaseLink * l) { m_inputs.remove(l); }

//    void addInput(BaseLink * l)
//    {
//        if((std::find(m_inputs.begin(), m_inputs.end(),l)) != m_inputs.end())
//            m_inputs.push_back(l);
//    }

//    const std::list<BaseLink*>& getInputs() { return m_inputs; }

//protected:
//    std::list<BaseLink*> m_inputs;
};

class TaskRequirements {
public:
    typedef std::shared_ptr<TaskRequirements> SPtr;

    std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));}

    virtual bool canExecute(LocalTask * ) = 0;

//    virtual void removeLink(BaseLink * l) { m_concernedLinks.remove(l); }

//    virtual void addLink(BaseLink * l)
//    {
//        std::list<BaseLink*>::iterator it;
//        if((std::find(m_concernedLinks.begin(), m_concernedLinks.end(),l)) != m_concernedLinks.end())
//            m_concernedLinks.push_back(l);
//    }

//    const std::list<BaseLink*>& getConcernedLinks() { return m_concernedLinks; }
//protected:

//    std::list<BaseLink*> m_concernedLinks;

};

class LocalTask {
    friend class TaskNode;
public:

    typedef std::shared_ptr<LocalTask> SPtr;

    struct TaskConstructor {
        LocalTask * m_task;

        TaskConstructor(LocalTask * t) : m_task(t) {}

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
            m_task->m_requirementsMet = false;
            m_task->m_requirements.push_back(sptr);
//            for(auto link : sptr->getConcernedLinks())
//            {
//                get()->registerRequirementsLink(link,*this);
//            }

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
            m_task->m_inputs.push_back(sptr);
    //            for(auto link : sptr->getInputs())
    //            {
    //                get()->registerTaskLink(link,*this);
    //            }

            return *this;
        }
    };

//    class SPtr : public std::shared_ptr<LocalTask> {
//    public:
//        SPtr() : std::shared_ptr<LocalTask>() {}

//        explicit SPtr(LocalTask * t) : std::shared_ptr<LocalTask>(t) {}







//private:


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
    , m_requirementsMet(true)
    {}

    TaskNode * getNode() { return m_owner;}

    bool isValid() { return m_requirementsMet; }

    unsigned long getNumberOfExecution() const { return m_numberOfExecution; }

    const std::vector<TaskRequirements::SPtr > & getRequirements() { return m_requirements; }

    const std::vector<TaskInputs::SPtr > & getInputs() { return m_inputs; }


    inline void execute(TaskEvent::SPtr ev) {
//        if (!m_requirementsMet) return;
        m_task_function(ev);
    }

    const std::string & getName() const { return m_sub_task_name; }


    inline void uninstall(LocalTask::SPtr This) {
        unintall_tasks_on_links(This);
    }


    inline void notify_connection_change(SPtr This) {
        if (checkRequirements()) intall_tasks_on_links(This);
        else unintall_tasks_on_links(This);
    }


    void clearLinkFromTasks(BaseLink* l) {
//		auto it_task = m_execute_map.find(l);
//		auto it_requirements = m_requirements_map.find(l);
//		if ((it_task==m_execute_map.end()) && (it_requirements == m_requirements_map.end())) return;

//		if (it_task !=m_execute_map.end())
//		{
//			std::vector<LocalTask::SPtr> &tasksInput = it_task->second;
//			for (auto it = tasksInput.begin(); it != tasksInput.end(); it++)
//			{
//				for (auto itIn = (*it)->getInputs().begin(); itIn != (*it)->getInputs().end(); ++itIn)
//				{
//					(*itIn)->removeInput(l);
//				}
//			}
//			m_execute_map.erase(it_task);
//		}

//		if((it_requirements != m_requirements_map.end()))
//		{
//			std::vector<LocalTask::SPtr> & tasksRequirments = it_requirements->second;
//			for (auto it=tasksRequirments.begin();it!=tasksRequirments.end();it++)
//			{
//				for(auto itIn = (*it)->getRequirements().begin(); itIn != (*it)->getRequirements().end(); ++itIn)
//				{
//					(*itIn)->removeLink(l);
//				}
//			}
//			m_requirements_map.erase(it_requirements);
//		}
    }


private:
    TaskNode * m_owner;
    std::string m_sub_task_name;
    std::function<void(TaskEvent::SPtr)> m_task_function;
    std::vector<TaskRequirements::SPtr > m_requirements;
    std::vector<TaskInputs::SPtr >       m_inputs;
    unsigned long m_numberOfExecution;
    bool m_requirementsMet;


    inline bool checkRequirements() {
        for (unsigned i=0;i<getRequirements().size();i++) {
            auto & r = getRequirements()[i];
            if (! r->canExecute(this)) return false;
        }
        return true;
    }

    inline void intall_tasks_on_links(SPtr This) {
        for (unsigned i=0;i<m_inputs.size();i++) {
            m_inputs[i]->install(This);
        }
    }

    inline void unintall_tasks_on_links(SPtr This) {
        for (unsigned i=0;i<getInputs().size();i++) {
            m_inputs[i]->uninstall(This);
        }
    }
};

}
