#pragma once

#include <set>
#include <string>
#include <cmath>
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

                link->allocator()->add_delete_callback(this,[this,link](){
                    m_links.erase(link);
                    m_to_connect.erase(link);
                    uninstall();
                });
            }
        }
    }

    virtual ~TaskRequirement_Connected() {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->allocator()->del_delete_callback(this);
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
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->signal_connection.listen_start(this,
                                                  std::bind(&TaskRequirement_Connected::connection,this,std::placeholders::_1));

            (*it)->signal_disconnection.listen_start(this,
                                                  std::bind(&TaskRequirement_Connected::disconnection,this,std::placeholders::_1));
        }
    }

    void uninstall() override {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->signal_connection.listen_stop(this);
            (*it)->signal_disconnection.listen_stop(this);
        }
    }


    bool canExecute() override {
        return m_to_connect.empty();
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
            BaseConnectable* c = *it;
            m_links.insert(c);

            c->allocator()->add_delete_callback(this,[this,c]() {
               //  auto c = dynamic_cast<BaseDataSignal*>(l);
               //  if (c==NULL) return;

               //  auto it = m_links.find(c);
               //  if (it==m_links.cend()) return;


               //  auto & input = (*it)->getInputs();
               //  auto & output = (*it)->getOutputs();

               //  if (input.empty() && output.empty()) return;//no connected
               //  for (auto it_in=input.cbegin();it_in!=input.cend();it_in++) {
               //      if (BaseDataSignal * data = dynamic_cast<BaseDataSignal *>(*it_in)) {
               //          data->signal_validation.listen_stop(this);
               //          data->signal_invalidation.listen_stop(this);
               //      }
               //  }
               //  for (auto it_out=output.cbegin();it_out!=output.cend();it_out++) {
               //      if (BaseDataSignal * data = dynamic_cast<BaseDataSignal *>(*it_out)) {
               //          data->signal_validation.listen_stop(this);
               //          data->signal_invalidation.listen_stop(this);
               //      }
               //  }

                m_links.erase(c);
            });
        }
    }

    virtual ~TaskRequirement_DataValid() {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->allocator()->del_delete_callback(this);
        }

        for (auto it=m_installed_signals.cbegin();it!=m_installed_signals.cend();it++) {
            (*it)->allocator()->del_delete_callback(this);
            (*it)->signal_validation.listen_stop(this);
            (*it)->signal_invalidation.listen_stop(this);
        }
    }

    static inline SPtr create(const std::list<BaseConnectable *>& i) { return SPtr(new TaskRequirement_DataValid(i)); }

    bool connection(TaskEvent_Connection * ev) {
        auto it = m_links.find(ev->getSrc());
        if (it == m_links.cend()) return false; //connection to a link that is not listen

        if (BaseDataSignal* data = dynamic_cast<BaseDataSignal*>(ev->getDst())) {
            data->signal_validation.listen_start(this,
                                                 std::bind(&TaskRequirement_DataValid::data_validation,this,std::placeholders::_1));

            data->signal_invalidation.listen_start(this,
                                                   std::bind(&TaskRequirement_DataValid::data_invalidation,this,std::placeholders::_1));

            m_installed_signals.insert(data);

            data->allocator()->add_delete_callback(this,[this,data](){
                m_installed_signals.erase(data);
                uninstall();
            });
        } else {
            getTask()->invalidate();
        }

        return true;
    }

    bool disconnection(TaskEvent_Disconnection * ev) {
        auto it = m_links.find(ev->getSrc());
        if (it == m_links.cend()) return false; //connection to a link that is not listen

        if (BaseDataSignal* data = dynamic_cast<BaseDataSignal*>(ev->getDst())) {
            data->signal_validation.listen_stop(this);
            data->signal_invalidation.listen_stop(this);
            getTask()->invalidate();

            data->allocator()->del_delete_callback(this);

            m_installed_signals.erase(data);            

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
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->signal_connection.listen_start(this,
                                                  std::bind(&TaskRequirement_DataValid::connection,this,std::placeholders::_1));

            (*it)->signal_disconnection.listen_start(this,
                                                     std::bind(&TaskRequirement_DataValid::disconnection,this,std::placeholders::_1));
        }
    }

    void uninstall() override {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            (*it)->signal_connection.listen_stop(this);
            (*it)->signal_disconnection.listen_stop(this);
        }
        for (auto it=m_installed_signals.cbegin();it!=m_installed_signals.cend();it++) {
            (*it)->signal_validation.listen_stop(this);
            (*it)->signal_invalidation.listen_stop(this);
        }
        m_installed_signals.clear();
    }

    bool canExecute() override {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            auto & input = (*it)->getInputs();
            auto & output = (*it)->getOutputs();

            if (input.empty() && output.empty()) return false;//no connected
            for (auto it_in=input.cbegin();it_in!=input.cend();it_in++) {
                if (BaseDataSignal * data = dynamic_cast<BaseDataSignal *>(*it_in)) {
                    if (!data->isValid()) return false;
                }
            }
            for (auto it_out=output.cbegin();it_out!=output.cend();it_out++) {
                if (BaseDataSignal * data = dynamic_cast<BaseDataSignal *>(*it_out)) {
                    if (!data->isValid()) return false;
                }
            }
        }
        return true;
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
    std::set<BaseDataSignal*> m_installed_signals;
};

//////This task policy will execute as soon as all required connection are
template<class T>
class TaskInput_OnEvent : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnEvent<T>> SPtr;

    TaskInput_OnEvent(const std::list<ConnectableInputTask *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            ConnectableInputTask * t = *it;

            m_inputs_data_link.insert(t);
            t->allocator()->add_delete_callback(this,[this,t](){
                m_inputs_data_link.erase(t);

                LocalTask * task = getTask();
                if (!task) return;

                t->del_task_on_event(typeid(T), task);
            });
        }
    }

    virtual ~TaskInput_OnEvent() {
        for (auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->allocator()->del_delete_callback(this);
        }
        // uninstall();
    }

    static inline SPtr create(const std::list<ConnectableInputTask *>& i) { return SPtr(new TaskInput_OnEvent<T>(i)); }

    void addInput(ConnectableInputTask * in) {
        m_inputs_data_link.insert(in);

        LocalTask * task = getTask();
        if (!task) return;

        if (task->isRequirementMet()) {
            in->add_task_on_event(typeid(T), task);
        }
    }

    void install() override {
        LocalTask * task = getTask();
        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->add_task_on_event<T>(task);

            (*it)->signal_connection.listen_start(this,
                                                  std::bind(&TaskInput_OnEvent::notify_connection,this,std::placeholders::_1));

            (*it)->signal_disconnection.listen_start(this,
                                                     std::bind(&TaskInput_OnEvent::notify_disconnection,this,std::placeholders::_1));
        }
    }

    void uninstall() override {
        LocalTask *  task = getTask();

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->del_task_on_event<T>(task);

            (*it)->signal_connection.listen_stop(this);

            (*it)->signal_disconnection.listen_stop(this);

        }
    }

    void notify_connection(TaskEvent_Connection * ev) {
        LocalTask*  task = getTask();
        if (ev->getDst() == NULL) return;

        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->add_task_on_event(typeid(T),task);
    }

    void notify_disconnection(TaskEvent_Disconnection * ev) {
        LocalTask * task = getTask();
        if (!task) return;
        if (ev->getDst() == NULL) return;

        ConnectableInputTask * link = dynamic_cast<ConnectableInputTask*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->del_task_on_event(typeid(T), task);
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
            BaseSignalIn * s = *it;
            m_inputs_data_link.insert(s);

            s->allocator()->add_delete_callback(this,[this,s] {
                m_inputs_data_link.erase(s);

                LocalTask * task = getTask();
                if (!task) return;

                s->del_task_on_event(s->getTypeInfo(), task);
            });
        }
    }

    virtual ~TaskInput_OnSignal() {
        for (auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->allocator()->del_delete_callback(this);
        }
    }

    static inline SPtr create(const std::list<BaseSignalIn *>& i) { return SPtr(new TaskInput_OnSignal(i)); }

    void addInput(BaseSignalIn * in) {
        m_inputs_data_link.insert(in);

        LocalTask * task = getTask();

        if (task->isRequirementMet()) {
            in->add_task_on_event(in->getTypeInfo(), task);
        }
    }

    void install() override {
        LocalTask * task = getTask();

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->add_task_on_event((*it)->getTypeInfo(), task);

            (*it)->signal_connection.listen_start(this,
                                                  std::bind(&TaskInput_OnSignal::notify_connection,this,std::placeholders::_1));

            (*it)->signal_disconnection.listen_start(this,
                                                     std::bind(&TaskInput_OnSignal::notify_disconnection,this,std::placeholders::_1));

        }
    }

    void uninstall() override {
        LocalTask * task = getTask();

        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->del_task_on_event((*it)->getTypeInfo(), task);

            (*it)->signal_connection.listen_stop(this);

            (*it)->signal_disconnection.listen_stop(this);

        }
    }

    void notify_connection(TaskEvent_Connection * ev) {
        LocalTask * task = getTask();
        if (ev->getDst() == NULL) return;

        BaseSignalIn * link = dynamic_cast<BaseSignalIn*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->add_task_on_event(link->getTypeInfo(),task);
    }

    void notify_disconnection(TaskEvent_Disconnection * ev) {
        LocalTask * task = getTask();
        if (ev->getDst() == NULL) return;

        BaseSignalIn * link = dynamic_cast<BaseSignalIn*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->del_task_on_event(link->getTypeInfo(),task);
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
            BaseConnectable * c = *it;
            m_inputs_link.insert(c);
            c->allocator()->add_delete_callback(this,[this,c](){
                m_inputs_link.erase(c);

                LocalTask* task = getTask();
                c->signal_connection.do_del_task_on_event(task);
            });
        }
    }


    virtual ~TaskInput_OnConnection() {
        for (auto it=m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            (*it)->allocator()->del_delete_callback(this);
        }
        uninstall();
    }

    static inline SPtr create(const std::list<BaseConnectable *>& i) { return SPtr(new TaskInput_OnConnection(i)); }

    void addInput(BaseConnectable * in) {
        m_inputs_link.insert(in);
    }

    void install() override {
        LocalTask * task = getTask();
        for (auto it=m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            (*it)->signal_connection.do_add_task_on_event(task);
        }
    }

    void uninstall() override {
        LocalTask* task = getTask();
        for (auto it=m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            (*it)->signal_connection.do_del_task_on_event(task);
        }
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
            BaseConnectable * c = *it;
            m_inputs_link.insert(c);

            c->allocator()->add_delete_callback(this,[this,c](){
                m_inputs_link.erase(c);

                LocalTask * task = getTask();
                c->signal_disconnection.do_del_task_on_event(task);
            });
        }
    }

    virtual ~TaskInput_OnDisconnection() {
        for (auto it=m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            (*it)->allocator()->del_delete_callback(this);
        }
        uninstall();
    }

    static inline SPtr create(const std::list<BaseConnectable *>& i) { return SPtr(new TaskInput_OnDisconnection(i)); }

    void addInput(BaseConnectable * in) {
        m_inputs_link.insert(in);
    }

    void install() override {
        LocalTask* task = getTask();
        for (auto it=m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            (*it)->signal_disconnection.do_add_task_on_event(task);
        }
    }

    void uninstall() override {
        LocalTask * task = getTask();
        for (auto it=m_inputs_link.cbegin();it!=m_inputs_link.cend();it++) {
            (*it)->signal_disconnection.do_del_task_on_event(task);
        }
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

    virtual ~TaskInput_OnTaskValidation() {}

    static inline SPtr create() { return SPtr(new TaskInput_OnTaskValidation()); }

    void install() override {
        LocalTask * task = getTask();
        task->signal_task_validation.do_add_task_on_event(task);
    }

    void uninstall() override {
        LocalTask * task = getTask();
        task->signal_task_validation.do_del_task_on_event(task);
    }

    std::string toString() override {
        return std::string();
    }
};

class TaskInput_OnTaskInvalidation : public TaskInputs {
public:

    TaskInput_OnTaskInvalidation() {}

    virtual ~TaskInput_OnTaskInvalidation(){}

    static inline SPtr create() { return SPtr(new TaskInput_OnTaskInvalidation()); }

    void install() override {
        LocalTask * task = getTask();
        task->signal_task_invalidation.do_del_task_on_event(task);
    }

    void uninstall() override {
        LocalTask * task = getTask();
        if (!task) return;
        task->signal_task_invalidation.do_del_task_on_event(task);
    }

    std::string toString() override {
        return std::string();
    }
};

//small class installed on the input signal (to get event from connected pins)
class TaskInputs_Forward: public TaskInputs {
public:
    TaskInputs_Forward() {}
    std::string getClassName() override { return std::string("Forward Event"); }
    virtual void install() override {}
    virtual void uninstall() override {}
    std::string toString() override { return std::string(); }
};




//////This task policy will execute as soon as all required connection are
class TaskInput_OnParamModification : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnParamModification> SPtr;

    class ParamModificationEvent : public core::TaskEvent_Modification {
    public:

        ParamModificationEvent(core::BaseParams * p) : TaskEvent_Modification(p) {}
    };

    TaskInput_OnParamModification(const std::list<BaseParams *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_params.insert(*it);
        }
    }

    virtual ~TaskInput_OnParamModification() {}

    static inline SPtr create(const std::list<BaseParams *>& i) { return SPtr(new TaskInput_OnParamModification(i)); }

    void install() override {
        for(auto it=m_inputs_params.cbegin();it!=m_inputs_params.cend();it++) {
            BaseParams * data = *it;
            m_install_callbacks[data] = data->add_callback([this,data]() { executeTask(data); });

            data->allocator()->add_delete_callback(this,[this,data](){
                m_install_callbacks.erase(data);
                m_inputs_params.erase(data);
            });
        }
    }

    void uninstall() override {
        for(auto it=m_install_callbacks.cbegin();it!=m_install_callbacks.cend();it++) {
            it->first->del_callback(it->second);
        }
        m_install_callbacks.clear();
    }


    void executeTask(BaseParams * d) {
        ParamModificationEvent ev(d);
        getTask()->execute(&ev);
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
    std::map<BaseParams*,size_t> m_install_callbacks;
};

//////This task policy will execute as soon as all required connection are
class TaskInput_OnBaseSignal : public TaskInputs {
public:

    typedef std::shared_ptr<TaskInput_OnBaseSignal> SPtr;

    TaskInput_OnBaseSignal(const std::list<BaseSignal*>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            m_inputs_signals.insert(*it);
        }
    }

    virtual ~TaskInput_OnBaseSignal() {}

    static inline SPtr create(const std::list<BaseSignal *>& i) { return SPtr(new TaskInput_OnBaseSignal(i)); }

    void install() override {
        for(auto it=m_inputs_signals.cbegin();it!=m_inputs_signals.cend();it++) {
            (*it)->do_add_task_on_event(getTask());
        }
    }

    void uninstall() override {
        for(auto it=m_inputs_signals.cbegin();it!=m_inputs_signals.cend();it++) {
            (*it)->do_del_task_on_event(getTask());
        }
    }

    std::string toString() override {
        std::string res;
        for (auto it = m_inputs_signals.cbegin();it!=m_inputs_signals.cend();it++) {
            if (it!=m_inputs_signals.cbegin())  res+=", ";
            res+=core::helper::NameDecoder::decodeClassName((*it)->getTypeInfo());
        }
        return res;
    }

protected:
    std::set<BaseSignal*> m_inputs_signals;
};


typedef TaskInput_OnEvent<TaskEvent_Any> TaskInput_OnAnyEvent;
typedef TaskInput_OnEvent<TaskEvent_Modification> TaskInput_OnModification;
typedef TaskInput_OnEvent<TaskEvent_DataValidation> TaskInput_OnDataValidation;
typedef TaskInput_OnEvent<TaskEvent_DataInvalidation> TaskInput_OnDataInValidation;



}
