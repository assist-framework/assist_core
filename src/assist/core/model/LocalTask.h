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

namespace assist::core {

class TaskNode;

class LocalTask {
    friend class TaskNode;
public:
//    typedef std::shared_ptr<LocalTask> SPtr;
    class SPtr : public std::shared_ptr<LocalTask> {
    public:

        class TaskInputs {
        public:
            explicit TaskInputs(const std::list<BaseLink*>& inputs) : m_inputs(inputs) {}

            std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));};

            virtual bool canExecute(TaskEvent::UPtr& /*ev*/,const BaseLink * /*l*/ )	{ return true; }

            void removeInput(BaseLink * l) { m_inputs.remove(l); }

            void addInput(BaseLink * l)
            {
                std::list<BaseLink*>::iterator it;
                if((std::find(m_inputs.begin(), m_inputs.end(),l)) != m_inputs.end())
                    m_inputs.push_back(l);
            }

            const std::list<BaseLink*>& getInputs() { return m_inputs; }

        protected:
            std::list<BaseLink*> m_inputs;
        };

        class TaskRequirements {
        public:
            std::string getClassName() {return core::helper::NameDecoder::decodeClassName(typeid(*this));}

            virtual bool canExecute(LocalTask * ) { return true; }

            virtual void removeLink(BaseLink * l) { m_concernedLinks.remove(l); }

            virtual void addLink(BaseLink * l)
            {
                std::list<BaseLink*>::iterator it;
                if((std::find(m_concernedLinks.begin(), m_concernedLinks.end(),l)) != m_concernedLinks.end())
                    m_concernedLinks.push_back(l);
            }

            const std::list<BaseLink*>& getConcernedLinks() { return m_concernedLinks; }
        protected:

            std::list<BaseLink*> m_concernedLinks;

        };

        SPtr() : std::shared_ptr<LocalTask>() {}

        explicit SPtr(LocalTask * t) : std::shared_ptr<LocalTask>(t) {}

        const std::string & getName() const
        {
            return get()->m_sub_task_name;
        }

        template<class P,class... ARGS>
        SPtr & addRequirements(ARGS... args){
            return addRequirements(std::shared_ptr<TaskRequirements>(new P(args...)));
        }

        template<class P>
        SPtr & addRequirements(){
            return addRequirements(std::shared_ptr<TaskRequirements>(new P()));
        }

        template<class P>
        SPtr & addRequirements(const std::list<BaseLink*> & list){
            return addRequirements(std::shared_ptr<TaskRequirements>(new P(list)));
        }

        SPtr & addRequirements(std::shared_ptr<TaskRequirements> sptr){
            get()->m_requirementsMet = false;
            get()->m_requirements.push_back(sptr);
            for(auto link : sptr->getConcernedLinks())
            {
                get()->registerRequirementsLink(link,*this);
            }

            return *this;
        }


        template<class P>
        SPtr & addInputs(){
            return addInputs(std::shared_ptr<TaskInputs>(new P()));
        }

        template<class P>
        SPtr & addInputs(const std::list<BaseLink*> & list){
            return addInputs(std::shared_ptr<TaskInputs>(new P(list)));
        }

        SPtr & addInputs(std::shared_ptr<TaskInputs> sptr){
            get()->m_inputs.push_back(sptr);
            for(auto link : sptr->getInputs())
            {
                get()->registerTaskLink(link,*this);
            }

            return *this;
        }



        inline void execute() { get()->execute(); }
    };

    LocalTask(TaskNode * tn, std::string name, std::function<void()> c)
    : m_owner(tn)
    , m_sub_task_name(std::move(name))
    , m_callback(std::move(c))
    , m_numberOfExecution(0)
    , m_requirementsMet(true)
    {}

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

    bool inline testRequirements(TaskEvent::UPtr& e,const BaseLink * /*l*/)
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

    TaskNode * getNode() { return m_owner;}

    std::vector<std::shared_ptr<SPtr::TaskRequirements> > & getRequirements()
    {
        return m_requirements;
    }

    std::vector<std::shared_ptr<SPtr::TaskInputs> >		  & getInputs()
    {
        return m_inputs;
    }

    unsigned long getNumberOfExecution() const
    {
        return m_numberOfExecution;
    }

private:
    TaskNode * m_owner;
    std::string m_sub_task_name;
    std::function<void()> m_callback;
    std::vector<std::shared_ptr<SPtr::TaskRequirements> > m_requirements;
    std::vector<std::shared_ptr<SPtr::TaskInputs> >       m_inputs;
    unsigned long m_numberOfExecution;

    bool m_requirementsMet;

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

    void forceExecute();

    void registerTaskLink(BaseLink* l, LocalTask::SPtr task);

    void registerRequirementsLink(BaseLink* l, LocalTask::SPtr task);
};

}
