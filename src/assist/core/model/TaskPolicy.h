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

    typedef std::shared_ptr<TaskRequirement_Connected> SPtr;

    TaskRequirement_Connected(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseDataLink * link = dynamic_cast<BaseDataLink*>(*it);
            if (! link) continue;
            m_links.insert(link); //list of links to track

            if (! link->isConnected()) //check is the link is already connected
                m_to_connect.insert(link); //if not we wait for connection
        }
    }

    static inline SPtr create(const std::list<BaseLink *>& i) { return SPtr(new TaskRequirement_Connected(i)); }

    void addLink(BaseLink* l) {
        BaseDataLink * link = dynamic_cast<BaseDataLink*>(l);

        auto it = m_links.find(link);
        if (it != m_links.cend()) return; // the link is already there

        m_links.insert(link);
        if (!link->isConnected()) {
            m_to_connect.insert(link);
            getTask()->updateValidity();
        }

    }

    void connection(TaskEvent_Connection * ev) {
        BaseDataLink * link = dynamic_cast<BaseDataLink*>(ev->getLink());
        if (!link) return;

        auto it = m_links.find(link);
        if (it==m_links.cend()) return;

        if (!(*it)->isConnected()) return;
        m_to_connect.erase(*it);
    }

    void disconnection(TaskEvent_Disconnection * ev) {
        BaseDataLink * link = dynamic_cast<BaseDataLink*>(ev->getLink());
        if (!link) return;

        auto it = m_links.find(link);
        if (it==m_links.cend()) return;

        m_to_connect.insert(*it);
    }

    void install() override {
        listen_start<TaskEvent_Connection>(getTask()->getOwner(),
                                           std::bind(&TaskRequirement_Connected::connection,this,std::placeholders::_1));

        listen_start<TaskEvent_Disconnection>(getTask()->getOwner(),
                                              std::bind(&TaskRequirement_Connected::disconnection,this,std::placeholders::_1));
    }

    void uninstall() override {
        listen_stop<TaskEvent_Connection>(getTask()->getOwner());
        listen_stop<TaskEvent_Disconnection>(getTask()->getOwner());
    }


    bool canExecute() override {
        return m_to_connect.empty();
    }

    void clearLinkFromTasks(BaseLink* l) override {
        BaseDataLink * link = dynamic_cast<BaseDataLink*>(l);
        if (!link) return;

        auto it = m_links.find(link);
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

    typedef std::shared_ptr<TaskRequirement_DataValid> SPtr;

    TaskRequirement_DataValid(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseDataLink * link = dynamic_cast<BaseDataLink*>(*it);
            if (link) m_links.insert(link);
        }
    }

    static inline SPtr create(const std::list<BaseLink *>& i) { return SPtr(new TaskRequirement_DataValid(i)); }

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

        BaseDataContainer* data = (*it)->getLinked();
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

        BaseDataContainer* data = (*it)->getLinked();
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

    void uninstall() override {
        listen_stop<TaskEvent_Connection>(getTask()->getOwner());
        listen_stop<TaskEvent_Disconnection>(getTask()->getOwner());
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

        BaseDataContainer* data = (*it)->getLinked();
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

    typedef std::shared_ptr<TaskCondition> SPtr;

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

    static inline SPtr create(const std::list<BaseLink *>& i) { return SPtr(new TaskCondition_DataValid(i)); }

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
class TaskCondition_Lambda : public TaskCondition {
public:

    typedef std::shared_ptr<TaskCondition_Lambda> SPtr;

    TaskCondition_Lambda(std::function<bool()> f)
    : m_function(f) {}

    static inline SPtr create(std::function<bool()> f) { return SPtr(new TaskCondition_Lambda(f)); }

    bool canExecute() override {
        return m_function();
    }

    void clearLinkFromTasks(BaseLink* ) override {}

private:
    std::function<bool()> m_function;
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

    typedef std::shared_ptr<TaskInput_OnEvent<T>> SPtr;

    TaskInput_OnEvent(const std::list<DataContainerAccessor *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
//            BaseLink * l = *it;
//            if (auto data = dynamic_cast<BaseDataLink*>(l)) {
                m_inputs_data_link.insert(*it);
//            }
        }
    }

    static inline SPtr create(const std::list<DataContainerAccessor *>& i) { return SPtr(new TaskInput_OnEvent<T>(i)); }

    void addInput(DataContainerAccessor * in) {
        m_inputs_data_link.insert(in);

        LocalTask::SPtr task = getTask();
        if (!task) return;

        if (task->isRequirementMet()) {
            in->add_task_on_event<T>(task->getOwner(),task.get());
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
            accessor->add_task_on_event<T>(task->getOwner(),task.get());
        }
    }

    bool connection(TaskEvent_Connection * ev) {
        DataContainerAccessor* acc = dynamic_cast<DataContainerAccessor*>(ev->getLink());
        if (acc == NULL) return false;

        auto it = m_inputs_data_link.find(acc);
        if (it == m_inputs_data_link.cend()) return false;

        LocalTask::SPtr task = getTask();
        if (!task) return false;

        DataContainerAccessor * accessor = *it;
        accessor->add_task_on_event<T>(task->getOwner(),task.get());
        return true;
    }

    bool disconnection(TaskEvent_Disconnection * ev) {
        DataContainerAccessor* acc = dynamic_cast<DataContainerAccessor*>(ev->getLink());
        if (acc == NULL) return false;

        auto it = m_inputs_data_link.find(acc);
        if (it == m_inputs_data_link.cend()) return false;

        LocalTask::SPtr task = getTask();
        if (!task) return false;

        DataContainerAccessor * accessor = *it;
        accessor->del_task_on_event<T>(task->getOwner(),task.get());
        return true;
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            DataContainerAccessor * accessor = *it;
            accessor->del_task_on_event<T>(task->getOwner(),task.get());
        }

        listen_stop<TaskEvent_Connection>(task->getOwner());
        listen_stop<TaskEvent_Disconnection>(task->getOwner());
    }

    void clearLinkFromTasks(BaseLink* l) override {
        DataContainerAccessor* acc = dynamic_cast<DataContainerAccessor*>(l);
        if (acc == NULL) return;

        auto it = m_inputs_data_link.find(acc);
        if (it == m_inputs_data_link.cend()) return;

        LocalTask::SPtr task = getTask();
        if (!task) return;

        (*it)->del_task_on_event<T>(task->getOwner(),task.get());

        m_inputs_data_link.erase(it);
    }

    bool accept_event(TaskEvent * ev, const Base * t) override {
        T * ev_c = dynamic_cast<T *>(ev);
        if (ev_c == NULL) return false;

        const BaseDataContainer * trigger = dynamic_cast<const BaseDataContainer *>(t);
        if (trigger == NULL) return false;

        for (auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            if ((*it)->hasData(trigger))
                return true;
        }
        return false;
    }

protected:
//    std::list<BaseLink*> m_inputs_generic;
    std::set<DataContainerAccessor*> m_inputs_data_link;
};


//////This task policy will execute as soon as all required connection are
class TaskInput_OnConnection : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnConnection> SPtr;

    TaskInput_OnConnection(const std::list<BaseConnectableLink *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_link.insert(*it);
        }
    }

    static inline SPtr create(const std::list<BaseConnectableLink *>& i) { return SPtr(new TaskInput_OnConnection(i)); }

    void addInput(BaseConnectableLink * in) {
        m_inputs_link.insert(in);
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->add_task_on_event(&typeid(TaskEvent_Connection), task->getOwner(),task.get());
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->del_task_on_event(&typeid(TaskEvent_Connection), task->getOwner(),task.get());
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_inputs_link.find(dynamic_cast<BaseDataLink*>(l));
        if (it == m_inputs_link.cend()) return;

        LocalTask::SPtr task = getTask();
        if (!task) return;

        task->getOwner()->del_task_on_event(&typeid(TaskEvent_Connection),task->getOwner(),task.get());

        m_inputs_link.erase(it);
    }

    bool accept_event(TaskEvent * ev,const Base * /*t*/) override {
        TaskEvent_Connection * ev_co = dynamic_cast<TaskEvent_Connection *>(ev);
        if (ev_co == NULL) return false;

        return m_inputs_link.find(ev_co->getLink())!=m_inputs_link.cend();
    }

protected:
    std::set<BaseConnectableLink*> m_inputs_link;
};

//////This task policy will execute as soon as all required connection are
class TaskInput_OnDisconnection : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnDisconnection> SPtr;

    TaskInput_OnDisconnection(const std::list<BaseConnectableLink *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_link.insert(*it);
        }
    }

    static inline SPtr create(const std::list<BaseConnectableLink *>& i) { return SPtr(new TaskInput_OnDisconnection(i)); }

    void addInput(BaseDataLink * in) {
        m_inputs_link.insert(in);
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->add_task_on_event(&typeid(TaskEvent_Disconnection), task->getOwner(),task.get());
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->del_task_on_event(&typeid(TaskEvent_Disconnection), task->getOwner(), task.get());
    }

    void clearLinkFromTasks(BaseLink* l) override {
        auto it = m_inputs_link.find(dynamic_cast<BaseDataLink*>(l));
        if (it == m_inputs_link.cend()) return;

        LocalTask::SPtr task = getTask();
        if (!task) return;

        task->getOwner()->del_task_on_event(&typeid(TaskEvent_Disconnection),task->getOwner(),task.get());

        m_inputs_link.erase(it);
    }

    bool accept_event(TaskEvent * ev,const Base * /*t*/) override {
        TaskEvent_Disconnection * ev_disc = dynamic_cast<TaskEvent_Disconnection *>(ev);
        if (ev_disc == NULL) return false;

        return m_inputs_link.find(ev_disc->getLink())!=m_inputs_link.cend();
    }

protected:
    std::set<BaseConnectableLink*> m_inputs_link;
};


////Special case of connection
////The input is not yet installed on the data so the event that is triggering the install will not be vcalled
////In this specific scenario we force the call of the task after installation
//template<>
//inline bool TaskInput_OnEvent<TaskEvent_Connection>::connection(TaskEvent_Connection * ev) {
//    DataContainerAccessor* acc = dynamic_cast<DataContainerAccessor*>(ev->getLink());
//    if (acc == NULL) return;

//    auto it = m_inputs_data_link.find(acc);
//    if (it == m_inputs_data_link.cend()) return ;

//    LocalTask::SPtr task = getTask();
//    if (!task) return;

////    DataContainerAccessor * accessor = *it;
////    accessor->add_task_on_event<TaskEvent_Connection>(task->getOwner(),task);

//    task->execute(ev);
//}

//template<>
//inline void TaskInput_OnEvent<TaskEvent_Disconnection>::disconnection(TaskEvent_Disconnection * ev) {
//    DataContainerAccessor* acc = dynamic_cast<DataContainerAccessor*>(ev->getLink());
//    if (acc == NULL) return;

//    auto it = m_inputs_data_link.find(acc);
//    if (it == m_inputs_data_link.cend()) return ;

//    LocalTask::SPtr task = getTask();
//    if (!task) return;

////    DataContainerAccessor * accessor = *it;
////    accessor->del_task_on_event<TaskEvent_Disconnection>(task->getOwner(),task);

//    task->execute(ev);
//}

class TaskInput_OnTaskValidation : public TaskInputs {
public:

    TaskInput_OnTaskValidation() {}

    static inline SPtr create() { return SPtr(new TaskInput_OnTaskValidation()); }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->add_task_on_event(&typeid(TaskEvent_TaskValidation),getTask()->getOwner(), task.get());

//        listen_start<TaskEvent_TaskValidation>(getTask()->getOwner(),
//                                               std::bind(&TaskInput_OnTaskValidation::validation,this,std::placeholders::_1));
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->del_task_on_event(&typeid(TaskEvent_TaskValidation),getTask()->getOwner(), task.get());

//        listen_stop<TaskEvent_TaskValidation>(getTask()->getOwner());
    }

//    bool validation(TaskEvent_TaskValidation * ev) {
//        LocalTask::SPtr task = getTask();
//        if (!task) return false;
//        if (ev->m_task==task.get()) return true;
//        return false;
//    }

    bool accept_event(TaskEvent * ev,const Base * /*t*/) override {
        TaskEvent_TaskValidation * ev_mod = dynamic_cast<TaskEvent_TaskValidation *>(ev);
        if (ev_mod == NULL) return false;

        LocalTask::SPtr task = getTask();
        if (!task) return false;

        return ev_mod->getTask() == task.get();
    }

    void clearLinkFromTasks(BaseLink*) override {}
};

class TaskInput_OnTaskInvalidation : public TaskInputs {
public:

    TaskInput_OnTaskInvalidation() {}

    static inline SPtr create() { return SPtr(new TaskInput_OnTaskInvalidation()); }

    void install() override {
//        listen_start<TaskEvent_TaskInvalidation>(getTask()->getOwner(),
//                                               std::bind(&TaskInput_OnTaskInvalidation::invalidation,this,std::placeholders::_1));
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->add_task_on_event(&typeid(TaskEvent_TaskInvalidation),getTask()->getOwner(), task.get());

//        listen_start<TaskEvent_TaskInvalidation>(getTask()->getOwner(),
//                                                 std::bind(&TaskInput_OnTaskInvalidation::invalidation,this,std::placeholders::_1));
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        task->getOwner()->del_task_on_event(&typeid(TaskEvent_TaskInvalidation),getTask()->getOwner(), task.get());

//        listen_stop<TaskEvent_TaskInvalidation>(getTask()->getOwner());
    }

    bool accept_event(TaskEvent * ev,const Base * /*t*/) override {
        TaskEvent_TaskInvalidation * ev_mod = dynamic_cast<TaskEvent_TaskInvalidation *>(ev);
        if (ev_mod == NULL) return false;

        LocalTask::SPtr task = getTask();
        if (!task) return false;

        return ev_mod->getTask() == task.get();
    }

//    //Nothing to do the function will be executed in the global tasks
//    bool invalidation(TaskEvent_TaskInvalidation * ev) {
//        LocalTask::SPtr task = getTask();
//        if (!task) return false;
//        if (ev->m_task==task.get()) return true;
//        return false;

//    }

    void clearLinkFromTasks(BaseLink*) override {}
};


typedef TaskInput_OnEvent<TaskEvent_Modification> TaskInput_OnModification;
typedef TaskInput_OnEvent<TaskEvent_DataValidation> TaskInput_OnDataValidation;
typedef TaskInput_OnEvent<TaskEvent_DataInvalidation> TaskInput_OnDataInValidation;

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
