#pragma once

#include <set>
#include <string>
#include <cmath>
#include <vector>
#include <functional>
#include <memory>
#include <list>

#include <assist/core/model/LocalTask.h>
#include <assist/core/model/BaseLinks.h>

namespace assist::core {

//This task policy will execute as soon as all required connection are
class TaskRequirement_Connected : public TaskRequirements {
public:

    typedef std::shared_ptr<TaskRequirement_Connected> SPtr;

    TaskRequirement_Connected(const std::list<BaseLink*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseLink * link = *it;
            m_links.insert(link); //list of links to track

            if (! link->hasInput() && ! link->hasOutput()) { //check is the link is already connected
                m_to_connect.insert(link); //if not we wait for connection
                link->addListner(this);
            }
        }
    }

    virtual ~TaskRequirement_Connected() {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->delListner(this);
        }
    }

    static inline SPtr create(const std::list<BaseLink *>& i) { return SPtr(new TaskRequirement_Connected(i)); }

    void addLink(BaseLink* link) {
        // BaseConnectable * link = dynamic_cast<BaseConnectable*>(l);

        auto it = m_links.find(link);
        if (it != m_links.cend()) return; // the link is already there

        m_links.insert(link);
        if (! link->hasInput() && ! link->hasOutput()) {//check is the link is already connected
            m_to_connect.insert(link);
            getTask()->updateValidity();
        }

    }

    bool connection(TaskEvent_Connection * ev) {
        BaseLink * link = dynamic_cast<BaseLink*>(ev->getSrc());
        if (!link) return false;

        auto it = m_links.find(link);
        if (it==m_links.cend()) return false;

        if (! (*it)->hasInput() && ! (*it)->hasOutput()) return false;

        m_to_connect.erase(*it);

        return true;
    }

    bool disconnection(TaskEvent_Disconnection * ev) {
        BaseLink * link = dynamic_cast<BaseLink*>(ev->getSrc());
        if (!link) return false;

        auto it = m_links.find(link);
        if (it==m_links.cend()) return false;

        m_to_connect.insert(*it);

        return true;
    }

    void install() override {
        getTask()->getOwner()->signal_connection.listen_start(this,
                                            std::bind(&TaskRequirement_Connected::connection,this,std::placeholders::_1));

        getTask()->getOwner()->signal_disconnection.listen_start(this,
                                              std::bind(&TaskRequirement_Connected::disconnection,this,std::placeholders::_1));
    }

    void uninstall() override {
        getTask()->getOwner()->signal_connection.listen_stop(this);
        getTask()->getOwner()->signal_disconnection.listen_stop(this);
    }


    bool canExecute() override {
        return m_to_connect.empty();
    }

    void notify_deleted(DeleteNotifyer* l) override {
        BaseLink * link = dynamic_cast<BaseLink*>(l);
        if (!link) return;

        auto it = m_links.find(link);
        if (it==m_links.cend()) return;

        m_links.erase(it);
        m_to_connect.erase(*it);
        l->delListner(this);

        uninstall();
    }

    std::string toString() override {
        std::string res;
        for (auto it = m_links.cbegin();it!=m_links.cend();it++) {
            if (it!=m_links.cbegin())  res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

private:
    std::set<BaseLink*> m_links;
    std::set<BaseLink*> m_to_connect;
};

//This task policy will execute as soon as all required connection are
class TaskRequirement_DataValid : public TaskRequirements {
public:

    typedef std::shared_ptr<TaskRequirement_DataValid> SPtr;

    TaskRequirement_DataValid(const std::list<BaseConnectable*> & l) {
        for (auto it=l.cbegin();it!=l.cend();it++) {
            BaseConnectable * link = dynamic_cast<BaseConnectable*>(*it);
            if (link) {
                link->addListner(this);
                m_links.insert(link);
            }
        }
    }

    virtual ~TaskRequirement_DataValid() {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->delListner(this);
        }
    }

    static inline SPtr create(const std::list<BaseConnectable *>& i) { return SPtr(new TaskRequirement_DataValid(i)); }

    bool connection(TaskEvent_Connection * ev) {
        auto it = m_links.find(dynamic_cast<BaseConnectable *>(ev->getSrc()));
        if (it == m_links.cend()) return false; //connection to a link that is not listen

        if (BaseDataContainer* data = dynamic_cast<BaseDataContainer*>(ev->getDst())) {
            data->signal_validation.listen_start(this,
                                                 std::bind(&TaskRequirement_DataValid::data_validation,this,std::placeholders::_1));

            data->signal_invalidation.listen_start(this,
                                                   std::bind(&TaskRequirement_DataValid::data_invalidation,this,std::placeholders::_1));
        } else {
            getTask()->invalidate();
        }

        return true;
    }

    bool disconnection(TaskEvent_Disconnection * ev) {
        auto it = m_links.find(dynamic_cast<BaseDataContainer *>(ev->getSrc()));
        if (it == m_links.cend()) return false; //connection to a link that is not listen

        if (BaseDataContainer* data = dynamic_cast<BaseDataContainer*>(ev->getDst())) {
            data->signal_validation.listen_stop(this);
            data->signal_invalidation.listen_stop(this);
            getTask()->invalidate();
        } else {
            getTask()->invalidate();
        }

        return true;
    }

    //Nothing to do when the validation of the data will be called.
    //The requirements will be tested afterward
    bool data_validation(TaskEvent_DataValidation * ) {
        return true;
    }

    //Nothing to do when the validation of the data will be called.
    //The requirements will be tested afterward
    bool data_invalidation(TaskEvent_DataInvalidation * ) {
        return true;
    }

    void install() override {
        getTask()->getOwner()->signal_connection.listen_start(this,
                                            std::bind(&TaskRequirement_DataValid::connection,this,std::placeholders::_1));

        getTask()->getOwner()->signal_disconnection.listen_start(this,
                                              std::bind(&TaskRequirement_DataValid::disconnection,this,std::placeholders::_1));
    }

    void uninstall() override {
        getTask()->getOwner()->signal_connection.listen_stop(this);
        getTask()->getOwner()->signal_disconnection.listen_stop(this);
    }

    bool canExecute() override {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            auto & input = (*it)->getInputs();
            auto & output = (*it)->getOutputs();

            if (input.empty() && output.empty()) return false;//no connected
            for (auto it_in=input.cbegin();it_in!=input.cend();it_in++) {
                if (BaseDataContainer * data = dynamic_cast<BaseDataContainer *>(*it_in)) {
                    if (!data->isValid()) return false;
                }
            }
            for (auto it_out=output.cbegin();it_out!=output.cend();it_out++) {
                if (BaseDataContainer * data = dynamic_cast<BaseDataContainer *>(*it_out)) {
                    if (!data->isValid()) return false;
                }
            }
        }
        return true;
    }

    void notify_deleted(DeleteNotifyer* l) override {
        auto c = dynamic_cast<BaseConnectable*>(l);
        if (c==NULL) return;

        auto it = m_links.find(c);
        if (it==m_links.cend()) return;

        uninstall();

        auto & input = (*it)->getInputs();
        auto & output = (*it)->getOutputs();

        if (input.empty() && output.empty()) return;//no connected
        for (auto it_in=input.cbegin();it_in!=input.cend();it_in++) {
            if (BaseDataContainer * data = dynamic_cast<BaseDataContainer *>(*it_in)) {
                data->signal_validation.listen_stop(this);
                data->signal_invalidation.listen_stop(this);
            }
        }
        for (auto it_out=output.cbegin();it_out!=output.cend();it_out++) {
            if (BaseDataContainer * data = dynamic_cast<BaseDataContainer *>(*it_out)) {
                data->signal_validation.listen_stop(this);
                data->signal_invalidation.listen_stop(this);
            }
        }

        m_links.erase(it);
        l->delListner(this);
    }

    std::string toString() override {
        std::string res;
        for (auto it = m_links.cbegin();it!=m_links.cend();it++) {
            if (it!=m_links.cbegin())  res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

private:
    std::set<BaseConnectable*> m_links;
};

//////This task policy will execute as soon as all required connection are
template<class T>
class TaskInput_OnEvent : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnEvent<T>> SPtr;

    TaskInput_OnEvent(const std::list<ConnectableInputTask *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_data_link.insert(*it);
            (*it)->addListner(this);
        }
    }

    virtual ~TaskInput_OnEvent() {
        for (auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->delListner(this);
        }
        uninstall();
    }

    static inline SPtr create(const std::list<ConnectableInputTask *>& i) { return SPtr(new TaskInput_OnEvent<T>(i)); }

    void addInput(ConnectableInputTask * in) {
        m_inputs_data_link.insert(in);

        LocalTask::SPtr task = getTask();
        if (!task) return;

        if (task->isRequirementMet()) {
            in->add_task_on_event(typeid(T), in, task.get());
        }
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->add_task_on_event<T>(*it,task.get());
        }

        getTask()->getOwner()->signal_connection.listen_start(this,
                                            std::bind(&TaskInput_OnEvent::notify_connection,this,std::placeholders::_1));

        getTask()->getOwner()->signal_disconnection.listen_start(this,
                                            std::bind(&TaskInput_OnEvent::notify_disconnection,this,std::placeholders::_1));
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->del_task_on_event<T>((*it),task.get());
        }
    }

    void notify_connection(TaskEvent_Connection * ev) {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        if (ev->getDst() == NULL) return;

        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->add_task_on_event(typeid(T),(*it),task.get());
    }

    void notify_disconnection(TaskEvent_Disconnection * ev) {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        if (ev->getDst() == NULL) return;

        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->del_task_on_event(typeid(T), (*it),task.get());
    }

    void notify_deleted(DeleteNotifyer* l) override {
        BaseConnectable* acc = dynamic_cast<BaseConnectable*>(l);
        if (acc == NULL) return;

        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(l);
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it == m_inputs_data_link.cend()) return;

        LocalTask::SPtr task = getTask();
        if (!task) return;

        (*it)->del_task_on_event(typeid(T), (*it),task.get());

        m_inputs_data_link.erase(it);
        l->delListner(this);
    }

    std::string toString() override {
        std::string res;
        for (auto it = m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            if (it!=m_inputs_data_link.cbegin()) res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

protected:
    std::set<ConnectableInputTask*> m_inputs_data_link;
};

//////This task policy will execute as soon as all required connection are
class TaskInput_OnSignal : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnSignal> SPtr;

    TaskInput_OnSignal(const std::list<BaseSignalIn *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_data_link.insert(*it);
            (*it)->addListner(this);
        }
    }

    virtual ~TaskInput_OnSignal() {
        for (auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->delListner(this);
        }
        uninstall();
    }

    static inline SPtr create(const std::list<BaseSignalIn *>& i) { return SPtr(new TaskInput_OnSignal(i)); }

    void addInput(BaseSignalIn * in) {
        m_inputs_data_link.insert(in);

        LocalTask::SPtr task = getTask();
        if (!task) return;

        if (task->isRequirementMet()) {
            in->add_task_on_event(in->getTypeInfo(), in,task.get());
        }
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->add_task_on_event((*it)->getTypeInfo(), (*it),task.get());
        }

        getTask()->getOwner()->signal_connection.listen_start(this,
                                            std::bind(&TaskInput_OnSignal::notify_connection,this,std::placeholders::_1));

        getTask()->getOwner()->signal_disconnection.listen_start(this,
                                            std::bind(&TaskInput_OnSignal::notify_disconnection,this,std::placeholders::_1));
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->del_task_on_event((*it)->getTypeInfo(), (*it),task.get());
        }
    }

    void notify_connection(TaskEvent_Connection * ev) {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        if (ev->getDst() == NULL) return;

        BaseSignalIn * link = dynamic_cast<BaseSignalIn*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->add_task_on_event(link->getTypeInfo(),(*it),task.get());
    }

    void notify_disconnection(TaskEvent_Disconnection * ev) {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        if (ev->getDst() == NULL) return;

        BaseSignalIn * link = dynamic_cast<BaseSignalIn*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->del_task_on_event(link->getTypeInfo(),(*it),task.get());
    }

    void notify_deleted(DeleteNotifyer* l) override {
        BaseSignalIn* acc = dynamic_cast<BaseSignalIn*>(l);
        if (acc == NULL) return;

        auto it = m_inputs_data_link.find(acc);
        if (it == m_inputs_data_link.cend()) return;

        LocalTask::SPtr task = getTask();
        if (!task) return;

        (*it)->del_task_on_event((*it)->getTypeInfo(), (*it),task.get());

        m_inputs_data_link.erase(it);
        l->delListner(this);
    }

    std::string toString() override {
        std::string res;
        for (auto it = m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            if (it!=m_inputs_data_link.cbegin())  res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

protected:
    std::set<BaseSignalIn*> m_inputs_data_link;
};

//////This task policy will execute as soon as all required connection are
class TaskInput_OnConnection : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnConnection> SPtr;

    TaskInput_OnConnection(const std::list<BaseConnectable*>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_link.insert(*it);
            (*it)->addListner(this);
        }
    }


    virtual ~TaskInput_OnConnection() {
        for (auto it=m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            (*it)->delListner(this);
        }
        uninstall();
    }

    static inline SPtr create(const std::list<BaseConnectable *>& i) { return SPtr(new TaskInput_OnConnection(i)); }

    void addInput(BaseConnectable * in) {
        m_inputs_link.insert(in);
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->getOwner()->signal_connection;

        signal->add_task_on_event(typeid(TaskEvent_Connection), signal, task.get());
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->getOwner()->signal_connection;

        signal->del_task_on_event(typeid(TaskEvent_Connection), signal, task.get());
    }

    void notify_deleted(DeleteNotifyer* l) override {
        auto it = m_inputs_link.find(dynamic_cast<BaseConnectable*>(l));
        if (it == m_inputs_link.cend()) return;

        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->getOwner()->signal_connection;

        signal->del_task_on_event(typeid(TaskEvent_Connection),signal,task.get());

        m_inputs_link.erase(it);
        l->delListner(this);
    }

    std::string toString() override {
        std::string res;
        for (auto it = m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            if (it!=m_inputs_link.cbegin())  res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

protected:
    std::set<BaseConnectable*> m_inputs_link;
};

//////This task policy will execute as soon as all required connection are
class TaskInput_OnDisconnection : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnDisconnection> SPtr;

    TaskInput_OnDisconnection(const std::list<BaseConnectable *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_link.insert(*it);
            (*it)->addListner(this);
        }
    }

    virtual ~TaskInput_OnDisconnection() {
        for (auto it=m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            (*it)->delListner(this);
        }
        uninstall();
    }

    static inline SPtr create(const std::list<BaseConnectable *>& i) { return SPtr(new TaskInput_OnDisconnection(i)); }

    void addInput(BaseConnectable * in) {
        m_inputs_link.insert(in);
    }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->getOwner()->signal_disconnection;
        signal->add_task_on_event(typeid(TaskEvent_Disconnection), signal,task.get());
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->getOwner()->signal_disconnection;
        signal->del_task_on_event(typeid(TaskEvent_Disconnection), signal, task.get());
    }

    void notify_deleted(DeleteNotifyer* l) override {
        auto it = m_inputs_link.find(dynamic_cast<BaseConnectable*>(l));
        if (it == m_inputs_link.cend()) return;

        LocalTask::SPtr task = getTask();
        if (!task) return;

        auto * signal = &task->getOwner()->signal_disconnection;
        signal->del_task_on_event(typeid(TaskEvent_Disconnection),signal,task.get());

        m_inputs_link.erase(it);
        l->delListner(this);
    }

    std::string toString() override {
        std::string res;
        for (auto it = m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            if (it!=m_inputs_link.cbegin())  res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

protected:
    std::set<BaseConnectable*> m_inputs_link;
};

class TaskInput_OnTaskValidation : public TaskInputs {
public:

    TaskInput_OnTaskValidation() {}

    static inline SPtr create() { return SPtr(new TaskInput_OnTaskValidation()); }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->signal_task_validation;

        signal->add_task_on_event(typeid(TaskEvent_TaskValidation),signal, task.get());
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->signal_task_validation;
        signal->del_task_on_event(typeid(TaskEvent_TaskValidation),signal, task.get());
    }

    void notify_deleted(DeleteNotifyer*) override {}

    std::string toString() override {
        return std::string();
    }
};

class TaskInput_OnTaskInvalidation : public TaskInputs {
public:

    TaskInput_OnTaskInvalidation() {}

    static inline SPtr create() { return SPtr(new TaskInput_OnTaskInvalidation()); }

    void install() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->signal_task_invalidation;

        signal->del_task_on_event(typeid(TaskEvent_TaskInvalidation),signal, task.get());
    }

    void uninstall() override {
        LocalTask::SPtr task = getTask();
        if (!task) return;
        auto * signal = &task->signal_task_invalidation;

        signal->del_task_on_event(typeid(TaskEvent_TaskInvalidation),signal, task.get());
    }

    void notify_deleted(DeleteNotifyer*) override {}

    std::string toString() override {
        return std::string();
    }
};

//small class installed on the input signal (to get event from connected pins)
class TaskInputs_Forward: public TaskInputs {
public:
    TaskInputs_Forward() {}
    std::string getClassName() override { return std::string("Forward Event"); }
    virtual void notify_deleted(DeleteNotifyer* ) override {}
    virtual void install() override {}
    virtual void uninstall() override {}
    std::string toString() override { return std::string(); }
};




//////This task policy will execute as soon as all required connection are
class TaskInput_OnParamModification : public TaskInputs {
public:

    class ParamModificationEvent : public core::TaskEvent {
    public:

        ParamModificationEvent(core::BaseParams * p) : m_params(p) {}

        BaseParams * getParam() { return m_params; }

    private:
        BaseParams * m_params;
    };

    typedef std::shared_ptr<TaskInput_OnParamModification> SPtr;

    TaskInput_OnParamModification(const std::list<BaseParams *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_params.insert(*it);
        }
    }

    virtual ~TaskInput_OnParamModification() {}

    static inline SPtr create(const std::list<BaseParams *>& i) { return SPtr(new TaskInput_OnParamModification(i)); }

    void install() override {
        for(auto it=m_inputs_params.cbegin();it!=m_inputs_params.cend();it++) {
            core::BaseParams * p = *it;

            p->addCallback(this,[this,p](){
                LocalTask::SPtr task = getTask();
                if (!task) return;

                ParamModificationEvent ev(p);
                task->execute(&ev);
            });
        }
    }

    void notify_deleted(DeleteNotifyer* ) override {}

    void uninstall() override {
        for(auto it=m_inputs_params.cbegin();it!=m_inputs_params.cend();it++) {
            (*it)->delCallback(this);
        }
    }

    std::string toString() override {
        std::string res;
        for (auto it = m_inputs_params.cbegin();it!=m_inputs_params.cend();it++) {
            if (it!=m_inputs_params.cbegin())  res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

protected:
    std::set<BaseParams*> m_inputs_params;
};



typedef TaskInput_OnEvent<TaskEvent_Any> TaskInput_OnAnyEvent;
typedef TaskInput_OnEvent<TaskEvent_Modification> TaskInput_OnModification;
typedef TaskInput_OnEvent<TaskEvent_DataValidation> TaskInput_OnDataValidation;
typedef TaskInput_OnEvent<TaskEvent_DataInvalidation> TaskInput_OnDataInValidation;



}
