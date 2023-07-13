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

    TaskRequirement_Connected(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseDataLink * link = dynamic_cast<BaseDataLink*>(*it);
            if (link) {
                m_links.insert(link);
                if (! link->isConnected()) m_to_connect.insert(link);
            }
        }
    }

    void notify_connection(BaseLink * l) override {
        m_to_connect.erase((BaseDataLink*) l);
    }

    void notify_disconnection(BaseLink * l) override {
        auto it = m_links.find((BaseDataLink*) l);
        if (it==m_links.cend()) return;
        m_to_connect.insert(*it);
    }

    bool canExecute() override {
        return m_to_connect.empty();
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_links.find((BaseDataLink*)l);
        if (it==m_links.cend()) return;

        m_links.erase(it);
        m_to_connect.erase(*it);
    }

private:
    std::set<BaseDataLink*> m_links;
    std::set<BaseDataLink*> m_to_connect;
};

//This task policy will execute as soon as all required connection are
class TaskRequirement_DataValid : public TaskRequirements {
public:

    TaskRequirement_DataValid(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseDataLink * link = dynamic_cast<BaseDataLink*>(*it);
            if (link) m_links.insert(link);
        }
    }

    void notify_connection(BaseLink * l) override {
        auto it = m_links.find((BaseDataLink*)l);
        if (it == m_links.cend()) return;
        if (! (*it)->getLinked()) return;

        (*it)->getLinked()->addRequirementTask<TaskEvent_DataValidation>(l,getTask());
    }

    void notify_disconnection(BaseLink * l) override {
        auto it = m_links.find((BaseDataLink*)l);
        if (it == m_links.cend()) return;
        if (! (*it)->getLinked()) return;

        (*it)->getLinked()->delRequirementTask<TaskEvent_DataValidation>(l,getTask());
    }

    bool canExecute() override {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            BaseDataLink * link = *it;
            if (!link->isConnected()) return false;
            if (!link->getLinked()->isValid()) return false;
        }
        return true;
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_links.find((BaseDataLink*)l);
        if (it==m_links.cend()) return;

        if ((*it)->getLinked())
            (*it)->getLinked()->delRequirementTask<TaskEvent_DataValidation>(l,getTask());

        m_links.erase(it);
    }

private:
    std::set<BaseDataLink*> m_links;
};

////This task policy will execute as soon as all required connection are
class TaskCondition_DataValid : public TaskCondition {
public:

    TaskCondition_DataValid(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            if (BaseDataListInput* BDLI =  dynamic_cast<BaseDataListInput*>(*it)) {
                m_links_list.insert(BDLI);
            } else if(BaseDataLink* datalink = dynamic_cast<BaseDataLink*>(*it)) {
                m_links_data.insert(datalink);
            } else {
                std::cerr << "Cannot add requirement on " << core::helper::NameDecoder::decodeFullName((*it)->getTypeInfo()) << std::endl;
            }
        }
    }

    bool canExecute() override {
        for (auto it=m_links_list.cbegin();it!=m_links_list.cend();it++) {
            for (auto it2=(*it)->getLinked().cbegin();it2!=(*it)->getLinked().cend();it2++) {
                if (! (*it2)->isValid())
                    return false;
            }
        }

        for (auto it=m_links_data.cbegin();it!=m_links_data.cend();it++) {
            if ((*it)->isConnectedToData()) {
                if (! (*it)->getLinked()->isValid())
                    return false;
            }
        }

        return true;
    }

    void clearLinkFromTasks(BaseLink* l) override {
        m_links_list.erase((BaseDataListInput*)l);
        m_links_data.erase((BaseDataLink*)l);
    }

private:
    std::set<BaseDataListInput*> m_links_list;
    std::set<BaseDataLink*> m_links_data;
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

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->addInputTask<TaskEvent_TaskValidation>(task);
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->delInputTask<TaskEvent_TaskValidation>(task);
    }

    void clearLinkFromTasks(BaseLink*) override {}
};

class TaskInput_OnTaskInvalidation : public TaskInputs {
public:

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->addInputTask<TaskEvent_TaskInvalidation>(task);
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->delInputTask<TaskEvent_TaskInvalidation>(task);
    }

    void clearLinkFromTasks(BaseLink*) override {}
};


class TaskInput_OnModification : public TaskInputs {
public:

    TaskInput_OnModification(const std::list<BaseLink*>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            BaseLink * l = *it;
            if (auto data = dynamic_cast<BaseDataLink*>(l)) {
                m_inputs_data_link.insert(data);
            }
        }
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->getLinked()) {
                data->getLinked()->addInputTask<TaskEvent_Modification>(data,task);
            }
        }
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->getLinked()) {
                data->getLinked()->delInputTask<TaskEvent_Modification>(data,task);
            }
        }
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_inputs_data_link.find((BaseDataLink*) l);
        if (it == m_inputs_data_link.cend()) return;

        if ((*it)->getLinked()) {
            LocalTask::SPtr task = getTask();
            if (!task) return;
            (*it)->getLinked()->delInputTask<TaskEvent_Modification>(*it,task);
        }

        m_inputs_data_link.erase(it);
    }

protected:
//    std::list<BaseLink*> m_inputs_generic;
    std::set<BaseDataLink*> m_inputs_data_link;
};


class TaskInput_OnDataValidation : public TaskInputs {
public:

    TaskInput_OnDataValidation(const std::list<BaseLink*>& inputs)
    {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            BaseLink * l = *it;
            if (auto data = dynamic_cast<BaseDataLink*>(l)) {
                m_inputs_data_link.insert(data);
            }
        }
    }

//    virtual bool canExecute(TaskEvent::SPtr& ev,const BaseLink * l ) override
//    {
////        if(std::find(m_inputs.cbegin(),m_inputs.cend(),l) != m_inputs.cend())
////            return testEventType<TaskEvent_DataValidation>(ev);
////        else
////            return false;
//        return true;
//    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->getLinked()) {
                data->getLinked()->addInputTask<TaskEvent_DataValidation>(data,task);
            }
        }
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->getLinked()) {
                data->getLinked()->delInputTask<TaskEvent_DataValidation>(data,task);
            }
        }
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_inputs_data_link.find((BaseDataLink*) l);
        if (it == m_inputs_data_link.cend()) return;

        if ((*it)->getLinked()) {
            LocalTask::SPtr task = getTask();
            if (!task) return;
            (*it)->getLinked()->delInputTask<TaskEvent_DataValidation>(*it,task);
        }

        m_inputs_data_link.erase(it);
    }

protected:
//    std::list<BaseLink*> m_inputs_generic;
    std::set<BaseDataLink*> m_inputs_data_link;
};

class TaskInput_OnConnection : public TaskInputs {
public:

    TaskInput_OnConnection(const std::list<BaseLink*>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            BaseLink * l = *it;
            if (auto data = dynamic_cast<BaseDataLink*>(l)) {
                m_inputs_data_link.insert(data);
            }
        }
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->getLinked()) {
                data->getLinked()->addInputTask<TaskEvent_Connection>(data,task);
            }
        }
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->getLinked()) {
                data->getLinked()->delInputTask<TaskEvent_Connection>(data,task);
            }
        }
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_inputs_data_link.find((BaseDataLink*) l);
        if (it == m_inputs_data_link.cend()) return;

        if ((*it)->getLinked()) {
            LocalTask::SPtr task = getTask();
            if (!task) return;
            (*it)->getLinked()->delInputTask<TaskEvent_Connection>(*it,task);
        }

        m_inputs_data_link.erase(it);
    }

protected:
//    std::list<BaseLink*> m_inputs_generic;
    std::set<BaseDataLink*> m_inputs_data_link;
};

class TaskInput_OnDisconnection : public TaskInputs {
public:

    TaskInput_OnDisconnection(const std::list<BaseLink*>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            BaseLink * l = *it;
            if (auto data = dynamic_cast<BaseDataLink*>(l)) {
                m_inputs_data_link.insert(data);
            }
        }
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->getLinked()) {
                data->getLinked()->addInputTask<TaskEvent_Disconnection>(data,task);
            }
        }
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            BaseDataLink * data = *it;
            if (data->getLinked()) {
                data->getLinked()->delInputTask<TaskEvent_Disconnection>(data,task);
            }
        }
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_inputs_data_link.find((BaseDataLink*) l);
        if (it == m_inputs_data_link.cend()) return;

        if ((*it)->getLinked()) {
            LocalTask::SPtr task = getTask();
            if (!task) return;
            (*it)->getLinked()->delInputTask<TaskEvent_Disconnection>(*it,task);
        }

        m_inputs_data_link.erase(it);
    }

protected:
//    std::list<BaseLink*> m_inputs_generic;
    std::set<BaseDataLink*> m_inputs_data_link;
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

}
