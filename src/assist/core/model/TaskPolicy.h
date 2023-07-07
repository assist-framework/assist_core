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

#include <assist/core/model/TaskNode.h>
#include <assist/core/model/LocalTask.h>

namespace assist::core {

//This task policy will execute as soon as all required connection are
class TaskRequirement_Connected : public TaskRequirements {
public:

    TaskRequirement_Connected(const std::list<BaseLink*> & l)
    : m_links(l) {
//        for (auto it=l.cbegin();it!=l.cend();it++) {

//            if (BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it))
//            {
//                m_concernedLinks.push_back(dataLink);
//            }
//            else if (BaseDataListInput* BDLI =  dynamic_cast<BaseDataListInput*>(*it))
//            {
//                m_concernedLinks.push_back(BDLI);
//            }

//            else
//            {
//                std::cerr << "Cannot add link " << (*it)->getName() << " in TaskRequirement_DataValid as it is not a BaseDataLink or a BaseDataLinkContainer" << std::endl;
//            }
//        }
    }


    bool canExecute(LocalTask* /*task*/) override {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            if (BaseDataListInput* BDLI =  dynamic_cast<BaseDataListInput*>(*it))
            {
                if(BDLI->getLinked().empty()) return false;
            }
            else if(!reinterpret_cast<BaseDataLink*>(*it)->isConnectedToData())
            {
                //WARNING reinterpret_cast is only possible because BaseLink appears as the first inheritance of all BaseDataLink child class
                return false;
            }

        }
        return true;
    }

//    virtual void addLink(BaseLink * l) override
//    {
//        BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(l);
//        std::list<BaseLink*>::iterator it;
//        if(dataLink && ((it = std::find(m_concernedLinks.begin(), m_concernedLinks.end(),l)) != m_concernedLinks.end()))
//            m_concernedLinks.push_back(l);
//    }

private:
    std::list<BaseLink*> m_links;
};

////This task policy will execute as soon as all required connection are
class TaskRequirement_DataValid : public TaskRequirements {
public:

    TaskRequirement_DataValid(const std::list<BaseLink*> & l) {
//        for (auto it=l.cbegin();it!=l.cend();it++) {

//            if (BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(*it))
//			{
//				m_concernedLinks.push_back(dataLink);
//			}
//			else if (BaseDataLinkContainer* BDLC =  dynamic_cast<BaseDataLinkContainer*>(*it))
//			{
//				m_concernedLinks.push_back(BDLC);
//			}

//			else if (BaseDataListInput* BDLI =  dynamic_cast<BaseDataListInput*>(*it))
//			{
//				m_concernedLinks.push_back(BDLI);
//			}

//            else
//			{
//				std::cerr << "Cannot add link " << (*it)->getName() << " in TaskRequirement_DataValid as it is not a BaseDataLink or a BaseDataLinkContainer" << std::endl;
//			}
//        }
    }


//    bool allValid()
//	{
//        for (auto it=m_concernedLinks.cbegin();it!=m_concernedLinks.cend();it++)
//		{
//			if(BaseDataLinkContainer* BDLC =  dynamic_cast<BaseDataLinkContainer*>(*it))
//			{
//				if(!BDLC->isValid())
//					return false;
//			}
//			if (BaseDataListInput* BDLI =  dynamic_cast<BaseDataListInput*>(*it))
//			{
//				for(auto link : BDLI->getLinked())
//					if(!link->isValid()) return false;
//			}
//			else
//			{
//				//WARNING reinterpret_cast is only possible because BaseLink appears as the first inheritance of all BaseDataLink child class
//				if(reinterpret_cast<BaseDataLink*>(*it)->isConnectedToData())
//				{
//					if(!reinterpret_cast<BaseDataLink*>(*it)->getLinked()->isValid())
//						return false;
//				}
//				else
//				{
//					return false;
//				}

//			}
//		}
//        return true;
//    }

    bool canExecute(LocalTask* /*task*/) override
    {
//		return allValid();
        std::cerr << "TODO TaskRequirement_DataValid "<< std::endl;
        return true;
    }

//	virtual void addLink(BaseLink * l) override
//	{
//		BaseDataLink* dataLink = dynamic_cast<BaseDataLink*>(l);
//		std::list<BaseLink*>::iterator it;
//		if(dataLink && ((it = std::find(m_concernedLinks.begin(), m_concernedLinks.end(),l)) != m_concernedLinks.end()))
//			m_concernedLinks.push_back(l);
//	}
};

////This task policy will execute as soon as all required connection are
//class TaskRequirement_AllLinkInputConnected : public TaskRequirements {
//public:
//	TaskRequirement_AllLinkInputConnected() {}

//    bool canExecute(LocalTask* task) override {
//        for (auto it=task->getNode()->getInputLinks().cbegin();it!=task->getNode()->getInputLinks().cend();it++) {
//            BaseDataLink::SPtr dataLink = std::dynamic_pointer_cast<BaseDataLink>(*it);
//            if(dataLink && !(dataLink->isConnectedToData())) return false;
//        }
//        return true;
//    }
//};

////This task policy will execute as soon as all required connection are
//class TaskRequirement_AllLinkOutputConnected : public TaskRequirements {
//public:
//	TaskRequirement_AllLinkOutputConnected() {}

//    bool canExecute(LocalTask* task) override {
//        for (auto it=task->getNode()->getOutputLinks().cbegin();it!=task->getNode()->getOutputLinks().cend();it++) {
//            BaseDataLink::SPtr dataLink = std::dynamic_pointer_cast<BaseDataLink>(*it);
//            if(dataLink && !(dataLink->isConnectedToData())) return false;
//        }
//        return true;
//    }
//};

////This task policy will execute as soon as all required connection are
//class TaskRequirement_Lambda : public TaskRequirements {
//public:

//	typedef std::function<bool ()> criteraFunction;

//	TaskRequirement_Lambda(criteraFunction & fun)
//	{
//		m_criteria = fun;
//	}

//    bool canExecute(LocalTask* /*task*/) override {
//		return m_criteria();
//    }

//private:
//	criteraFunction m_criteria;
//};


//////This task policy will execute as soon as all required connection are
//template<class... T>
//class TaskInput_OnEvent : public TaskInputs {
//public:

//	TaskInput_OnEvent(const std::list<BaseLink*>& inputs) : TaskInputs(inputs) {}


//    virtual bool canExecute(TaskEvent::SPtr& ev,const BaseLink * l ) override
//	{
////		if(!testEventType<T...>(ev))
////			return false;

////		for(auto link : m_inputs)
////		{
////			if(link == l)
////				return true;
////		}
////		return false;
//        return true;
//	}
//};


////This task policy will execute as soon as all required connection are
//template<class... T>
//class TaskInput_OneEventEach : public TaskInput_OnEvent<T...> {
//public:

//	TaskInput_OneEventEach(const std::list<BaseLink*>& inputs) : TaskInputs(inputs)
//	{
//		for(auto link : inputs)
//		{
//			m_inputModification[link] = 0;
//		}
//	}


//    virtual bool canExecute(TaskEvent::SPtr& ev,const BaseLink * l ) override
//	{
//		if(!testEventType<T...>(ev))
//			return false;

//		std::map<const BaseLink*,long>::iterator it;
//		if((it = m_inputModification.find(l)) == m_inputModification.end())
//			return false;
//		else
//			it->second += 1;

//		bool trigger = true;
//		for(auto it = m_inputModification.begin(); it!=m_inputModification.end(); ++it)
//		{
//			trigger &= (it->second != 0);
//		}

//		if(!trigger)
//			return false;

//		for(auto it = m_inputModification.begin(); it!=m_inputModification.end(); ++it)
//		{
//			it->second = 0;
//		}
//	}

//	std::map<const BaseLink*,long> m_inputModification;


//};

class TaskInput_OnTaskValidation : public TaskInputs {
public:

//	TaskInput_OnTaskValidation() : TaskInputs({}) {}

    virtual void install(LocalTask::SPtr ) {}

    virtual void uninstall(LocalTask::SPtr ) {}

//    virtual bool canExecute(TaskEvent::SPtr& ev,const BaseLink * /*l*/ ) override
//	{
////		return testEventType<TaskEvent_TaskValidation>(ev);
//        return true;
//	}
};



//class TaskInput_OnTaskInvalidation : public TaskInputs {
//public:

//    TaskInput_OnTaskInvalidation() : TaskInputs({}) {}


//    virtual bool canExecute(TaskEvent::SPtr& ev,const BaseLink * /*l*/ ) override
//    {
////        return testEventType<TaskEvent_TaskInvalidation>(ev);
//        return true;
//    }
//};


class TaskInput_OnModification : public TaskInputs {
public:

    TaskInput_OnModification(const std::list<BaseLink*>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            BaseLink * l = *it;
            if (auto data = dynamic_cast<BaseDataLink*>(l)) {
                m_inputs_data_link.push_back(data);
            }
        }
    }

//    virtual bool canExecute(TaskEvent::SPtr& ev,const BaseLink * l ) override
//    {
////        if(std::find(m_inputs.cbegin(),m_inputs.cend(),l) != m_inputs.cend())
////            return testEventType<TaskEvent_Modification>(ev);
////        else
////            return false;
//        return true;
//    }

    void install(LocalTask::SPtr t) override {
        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->isConnected()) {
                data->getLinked()->addTask<TaskEvent_Modification>(data,t);
            }
        }
    }

    void uninstall(LocalTask::SPtr t) override {
        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->isConnected()) {
                data->getLinked()->delTask<TaskEvent_Modification>(data,t);
            }
        }
    }

protected:
//    std::list<BaseLink*> m_inputs_generic;
    std::list<BaseDataLink*> m_inputs_data_link;
};


class TaskInput_OnDataValidation : public TaskInputs {
public:

    TaskInput_OnDataValidation(const std::list<BaseLink*>& inputs)
    {}

//    virtual bool canExecute(TaskEvent::SPtr& ev,const BaseLink * l ) override
//    {
////        if(std::find(m_inputs.cbegin(),m_inputs.cend(),l) != m_inputs.cend())
////            return testEventType<TaskEvent_DataValidation>(ev);
////        else
////            return false;
//        return true;
//    }

    void install(LocalTask::SPtr t) override {}

    void uninstall(LocalTask::SPtr t) override {}
};


//class TaskInput_OnDataInvalidation : public TaskInputs {
//public:

//    TaskInput_OnDataInvalidation(const std::list<BaseLink*>& inputs) : TaskInputs(inputs) {}

//    virtual bool canExecute(TaskEvent::SPtr& ev,const BaseLink * l ) override
//    {
////        if(std::find(m_inputs.cbegin(),m_inputs.cend(),l) != m_inputs.cend())
////            return testEventType<TaskEvent_DataInvalidation>(ev);
////        else
////            return false;
//        return true;
//    }
//};




//
////This task policy will execute as soon as all required connection are
//class TaskPolicy_OnConnectionAndModification : public TaskPolicy {
//public:
//
//    bool canExecute(TaskEvent::UPtr& ev,const BaseLink * ) override {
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
//    bool canExecute(TaskEvent::UPtr& ,const BaseLink * ) override {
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
//    bool canExecute(TaskEvent::UPtr& ,const BaseLink * ) override {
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
