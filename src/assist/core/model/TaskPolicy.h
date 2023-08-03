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
            if (! link) continue;
            m_links.insert(link); //list of links to track

            if (! link->isConnected()) //check is the link is already connected
                m_to_connect.insert(link); //if not we wait for connection
        }
    }

    void connection(TaskEvent_Connection * ev) {
        BaseLink * link = ev->as<TaskEvent_Connection>()->getLink();
        auto it = m_links.find((BaseDataLink*) link);
        if (it==m_links.cend()) return;
        if (!(*it)->isConnected()) return;
        m_to_connect.erase(*it);
    }

    void disconnection(TaskEvent_Disconnection * ev) {
        BaseLink * link = ev->as<TaskEvent_Connection>()->getLink();
        auto it = m_links.find((BaseDataLink*) link);
        if (it==m_links.cend()) return;
        m_to_connect.insert(*it);
    }

    void install() override {
        listen_start<TaskEvent_Connection>(getTask()->getOwner(),
                                           std::bind(&TaskRequirement_Connected::connection,this,std::placeholders::_1));

        listen_start<TaskEvent_Disconnection>(getTask()->getOwner(),
                                              std::bind(&TaskRequirement_Connected::disconnection,this,std::placeholders::_1));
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

//    void notifyEvent(TaskEvent * l) override {
//        if (ev->is<TaskEvent_Connection>()) {
//            BaseLink * link = ev->as<TaskEvent_Connection>()->getLink();
//            m_to_connect.erase((BaseDataLink*) link);
//        } else if (ev->is<TaskEvent_Disconnection>()) {
//            BaseLink * link = ev->as<TaskEvent_Connection>()->getLink();
//            auto it = m_links.find((BaseDataLink*) link);
//            if (it==m_links.cend()) return;
//            m_to_connect.insert(*it);
//        }
//    }

    void connection(TaskEvent_Connection * ev) {
        auto it = m_links.find((BaseDataLink *) ev->getLink());
        if (it == m_links.cend()) return; //connection to a link that is not listen

        BaseDataContainer* data = (*it)->getLinked()->getData();
        if (data == NULL) {
            getTask()->invalidate();
            return;
        }

        listen_start<TaskEvent_DataValidation>(data,
                                               std::bind(&TaskRequirement_DataValid::data_validation,this,std::placeholders::_1));

        listen_start<TaskEvent_DataInvalidation>(data,
                                                 std::bind(&TaskRequirement_DataValid::data_invalidation,this,std::placeholders::_1));
    }

    void disconnection(TaskEvent_Disconnection * ev) {
        auto it = m_links.find((BaseDataLink *) ev->getLink());
        if (it == m_links.cend()) return; //connection to a link that is not listen

        BaseDataContainer* data = (*it)->getLinked()->getData();
        if (data == NULL) {
            getTask()->invalidate();
            return;
        }

        listen_stop<TaskEvent_DataValidation>(data);

        listen_stop<TaskEvent_DataInvalidation>(data);

        getTask()->invalidate();
    }

    //Nothing to do when the validation of the data will be called.
    //The requirements will be tested afterward
    void data_validation(TaskEvent_DataValidation * ) {}

    //Nothing to do when the validation of the data will be called.
    //The requirements will be tested afterward
    void data_invalidation(TaskEvent_DataInvalidation * ) {}

    void install() override {
        listen_start<TaskEvent_Connection>(getTask()->getOwner(),
                                           std::bind(&TaskRequirement_DataValid::connection,this,std::placeholders::_1));

        listen_start<TaskEvent_Disconnection>(getTask()->getOwner(),
                                              std::bind(&TaskRequirement_DataValid::disconnection,this,std::placeholders::_1));
    }

//    void notifyEvent(BaseLink * l) override {
//        auto it = m_links.find((BaseDataLink*)l);
//        if (it == m_links.cend()) return;
//        if (! (*it)->getLinked()) return;

//        (*it)->getLinked()->addRequirementTask<TaskEvent_DataValidation>(l,getTask());
//    }

//    void notify_disconnection(BaseLink * l) override {
//        auto it = m_links.find((BaseDataLink*)l);
//        if (it == m_links.cend()) return;
//        if (! (*it)->getLinked()) return;

//        (*it)->getLinked()->delRequirementTask<TaskEvent_DataValidation>(l,getTask());
//    }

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

        BaseDataContainer* data = (*it)->getLinked()->getData();
        if (data == NULL) return;

        if ((*it)->getLinked()) {
            listen_stop<TaskEvent_DataValidation>(data);
            listen_stop<TaskEvent_DataInvalidation>(data);
        }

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
            if ((*it)->isConnected()) {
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
template<class T>
class TaskInput_OnEvent : public TaskInputs {
public:

    TaskInput_OnEvent(const std::list<DataContainerAccessor *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
//            BaseLink * l = *it;
//            if (auto data = dynamic_cast<BaseDataLink*>(l)) {
                m_inputs_data_link.insert(*it);
//            }
        }
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        listen_start<TaskEvent_Connection>(task->getOwner(),
                                           std::bind(&TaskInput_OnEvent::connection,this,std::placeholders::_1));

        listen_start<TaskEvent_Disconnection>(task->getOwner(),
                                              std::bind(&TaskInput_OnEvent::disconnection,this,std::placeholders::_1));

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            DataContainerAccessor * accessor = *it;
            if (accessor->getData()) {
                accessor->getData()->add_task_on_event<T>(task->getOwner(),task);
//                listen_start<T>(data->getLinked(),
//                                std::bind(&TaskInput_OnEvent::notify_event,this,std::placeholders::_1));
            }
        }
    }

    void connection(TaskEvent_Connection * ev) {
        auto it = m_inputs_data_link.find((BaseDataLink*) ev->getLink());
        if (it == m_inputs_data_link.cend()) return ;

        LocalTask::SPtr task = getTask();
        if (!task) return;

        DataContainerAccessor * accessor = *it;
        if (accessor->getData()) {
            accessor->getData()->add_task_on_event<T>(task->getOwner(),task);
        }
    }

    void disconnection(TaskEvent_Disconnection * ev) {
        auto it = m_inputs_data_link.find((BaseDataLink*) ev->getLink());
        if (it == m_inputs_data_link.cend()) return ;

        LocalTask::SPtr task = getTask();
        if (!task) return;

        DataContainerAccessor * accessor = *it;
        if (accessor->getData()) {
            accessor->getData()->del_task_on_event<T>(task->getOwner(),task);
        }
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            DataContainerAccessor * accessor = *it;
            if (accessor->getData()) {
                accessor->getData()->del_task_on_event<T>(task->getOwner(),task);
            }
        }

        listen_stop<TaskEvent_Connection>(task->getOwner());
        listen_stop<TaskEvent_Disconnection>(task->getOwner());
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_inputs_data_link.find((BaseDataLink*) l);
        if (it == m_inputs_data_link.cend()) return;


        if ((*it)->getData()) {
            LocalTask::SPtr task = getTask();
            if (!task) return;

            (*it)->getData()->del_task_on_event<T>(task->getOwner(),task);
        }

        m_inputs_data_link.erase(it);
    }

protected:
//    std::list<BaseLink*> m_inputs_generic;
    std::set<DataContainerAccessor*> m_inputs_data_link;
};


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
        task->getOwner()->add_task_on_event<TaskEvent_TaskValidation>(task->getOwner(), task);

//        listen_start<TaskEvent_TaskValidation>(getTask()->getOwner(),
//                                               std::bind(&TaskInput_OnTaskValidation::validation,this,std::placeholders::_1));
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->del_task_on_event<TaskEvent_TaskValidation>(task->getOwner(), task);

//        listen_stop<TaskEvent_TaskValidation>(getTask()->getOwner(),
//                                              std::bind(&TaskInput_OnTaskValidation::validation,this,std::placeholders::_1));

    }

//    void validation(TaskEvent_TaskValidation * ) {
//        LocalTask::SPtr task = getTask();
//        if (!task) return;
//        task->getOwner()->add_task_on_event<TaskEvent_TaskValidation>(this, task);
//    }

    void clearLinkFromTasks(BaseLink*) override {}
};

class TaskInput_OnTaskInvalidation : public TaskInputs {
public:

    void install() override {
//        listen_start<TaskEvent_TaskInvalidation>(getTask()->getOwner(),
//                                               std::bind(&TaskInput_OnTaskInvalidation::invalidation,this,std::placeholders::_1));
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->add_task_on_event<TaskEvent_TaskInvalidation>(task->getOwner(), task);
    }

//    void invalidation(TaskEvent_TaskInvalidation *) {
//        LocalTask::SPtr task = getTask();
//        if (!task) return;
//        task->getOwner()->add_task_on_event<TaskEvent_TaskInvalidation>(this, task);
//    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->del_task_on_event<TaskEvent_TaskInvalidation>(task->getOwner(), task);
    }

    void clearLinkFromTasks(BaseLink*) override {}
};


typedef TaskInput_OnEvent<TaskEvent_Modification> TaskInput_OnModification;
typedef TaskInput_OnEvent<TaskEvent_DataValidation> TaskInput_OnDataValidation;
typedef TaskInput_OnEvent<TaskEvent_DataInvalidation> TaskInput_OnDataInValidation;
typedef TaskInput_OnEvent<TaskEvent_Connection> TaskInput_OnConnection;
typedef TaskInput_OnEvent<TaskEvent_Disconnection> TaskInput_OnDisconnection;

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
