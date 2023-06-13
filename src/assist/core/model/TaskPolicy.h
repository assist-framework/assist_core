#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/TaskNode.h>

namespace assist::core {

using TaskRequirements=TaskNode::LocalTask::SPtr::TaskRequirements;
using TaskInputs=TaskNode::LocalTask::SPtr::TaskInputs;

//This task policy will execute as soon as all required connection are
class TaskRequirement_Connected : public TaskRequirements {
public:

	TaskRequirement_Connected(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
            if (dataLink) m_link_required.insert(dataLink);
            else std::cerr << "Cannot add link " << (*it)->getName() << " in TaskPolicy_Required as it is not a datalink" << std::endl;
        }
    }

    void setup(TaskNode::LocalTask::SPtr t) override
	{
//        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++)
//		{
//            if(t->getInputs().find((BaseLink*)(*it)) == t->getInputs().cend())
//			{
//				m_link_required_not_input.insert(*it);
//				t.registerInput(*it);
//			}
//        }
    }

    bool allConnected()
	{
        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++)
		{
            if(! (*it)->isConnectedToData()) return false;
        }
        return true;
    }

    bool canExecute(TaskNode* /*task*/) override
	{
		return allConnected();
    }

    void addInput(BaseDataLink * l) {
        m_link_required.insert(l);
    }

    void removeInput(BaseDataLink * l) {
        m_link_required.erase(l);
    }

private:
    std::set<BaseDataLink*> m_link_required;
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_AllLinkInputConnected : public TaskRequirements {
public:
	TaskPolicy_AllLinkInputConnected() {}

    bool canExecute(TaskNode* /*task*/) override {
        for (auto it=m_task->getNode()->getInputLinks().cbegin();it!=m_task->getNode()->getInputLinks().cend();it++) {
            BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
            if(dataLink && !(dataLink->isConnectedToData())) return false;
        }
        return true;
    }

    void setup(TaskNode::LocalTask::SPtr task) override {
        m_task = task.get();
    }

private:
    TaskNode::LocalTask * m_task;
};

//This task policy will execute as soon as all required connection are
class TaskPolicy_AllLinkOutputConnected : public TaskRequirements {
public:
	TaskPolicy_AllLinkOutputConnected() {}

    bool canExecute(TaskNode* /*task*/) override {
        for (auto it=m_task->getNode()->getOutputLinks().cbegin();it!=m_task->getNode()->getOutputLinks().cend();it++) {
            BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
            if(dataLink && !(dataLink->isConnectedToData())) return false;
        }
        return true;
    }

    void setup(TaskNode::LocalTask::SPtr task) override {
        m_task = task.get();
    }

private:
    TaskNode::LocalTask * m_task;
};


////This task policy will execute as soon as all required connection are
//class TaskPolicy_OnConnection : public TaskInputs {
//public:
//
//	TaskPolicy_OnConnection(const std::list<BaseLink*>& inputs) : TaskInputs(inputs) {}
//
//
//	bool canExecute(TaskEvent::SPtr ev,const BaseLink *) override {
//        return ev->type()==TaskEvent::EVENT_CONNECTION;
//    }
//};
//


////This task policy will execute as soon as all required connection are
template<class... T>
class TaskInput_OnEvent : public TaskInputs {
public:

	TaskInput_OnEvent(const std::list<BaseLink*>& inputs) : TaskInputs(inputs) {}


	virtual bool canExecute(TaskEvent::SPtr ev,const BaseLink * l ) override
	{
		std::cout<<"Event triggered : "<<ev->dynamicType()<<std::endl;

		if(!testEventType<T...>(ev))
			return false;

		for(auto link : m_inputs)
		{
			if(link == l)
				return true;
		}
		return false;
	}
};


//This task policy will execute as soon as all required connection are
template<class... T>
class TaskInput_OneEventEach : public TaskInput_OnEvent<T...> {
public:

	TaskInput_OneEventEach(const std::list<BaseLink*>& inputs) : TaskInputs(inputs)
	{
		for(auto link : inputs)
		{
			m_inputModification[link] = 0;
		}
	}


	virtual bool canExecute(TaskEvent::SPtr ev,const BaseLink * l ) override
	{
		if(!testEventType<T...>(ev))
			return false;

		std::map<const BaseLink*,long>::iterator it;
		if((it = m_inputModification.find(l)) == m_inputModification.end())
			return false;
		else
			it->second += 1;

		bool trigger = true;
		for(auto it = m_inputModification.begin(); it!=m_inputModification.end(); ++it)
		{
			trigger &= (it->second != 0);
		}

		if(!trigger)
			return false;

		for(auto it = m_inputModification.begin(); it!=m_inputModification.end(); ++it)
		{
			it->second = 0;
		}
	}

	std::map<const BaseLink*,long> m_inputModification;


};


//
////This task policy will execute as soon as all required connection are
//class TaskPolicy_OnConnectionAndModification : public TaskPolicy {
//public:
//
//    bool canExecute(TaskEvent::SPtr ev,const BaseLink * ) override {
//        return ev->type()==TaskEvent::EVENT_MODIFICATION ||
//               ev->type()==TaskEvent::EVENT_CONNECTION;
//    }
//};
//
////This task policy will execute as soon as all required connection are
//class TaskPolicy_Function: public TaskPolicy {
//public:
//
//    TaskPolicy_Function(std::function<bool()> f)
//    : m_function(f) {}
//
//    bool canExecute(TaskEvent::SPtr ,const BaseLink * ) override {
//        return m_function();
//    }
//
//
//private:
//    std::function<bool()> m_function;
//};
//
////This task policy will execute as soon as all required connection are
//class TaskPolicy_OneModificationEach : public TaskPolicy {
//public:
//
//    TaskPolicy_OneModificationEach(const std::list<BaseLink*> & l) {
//        for (auto it=l.cbegin();it!=l.cend();it++) {
//            BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it);
//            if (dataLink) addInput(dataLink);//link->getNumberOfModification();
//            else std::cerr << "Cannot add link " << (*it)->getName() << " in TaskPolicy_Required as it is not a datalink" << std::endl;
//        }
//    }
//
//    bool canExecute(TaskEvent::SPtr ,const BaseLink * ) override {
//
//        for (auto it=m_link_required.cbegin();it!=m_link_required.cend();it++) {
//            BaseDataLink* link = it->first;
//
//            if(link->getNumberOfModification() == it->second) {
//                return false;
//            }
//        }
//
//        for (auto it=m_link_required.begin();it!=m_link_required.end();it++) {
//            it->second = it->first->getNumberOfModification();
//        }
//        return true;
//    }
//
//    inline void addInput(BaseDataLink * l) {
//        m_link_required[l] = l->getNumberOfModification();
//    }
//
//    inline void removeInput(BaseDataLink * l) {
//        m_link_required.erase(l);
//    }
//
//private:
//    std::map<BaseDataLink*,long> m_link_required;
//
//};

}
