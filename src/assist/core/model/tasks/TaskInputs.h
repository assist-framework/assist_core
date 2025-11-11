#pragma once

#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include <list>

#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/Base.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {

class TaskInput_OnConnection : public virtual TaskInput_onEvent<TaskEvent_Connection>{
public:

    virtual void on_connection(core::TaskEvent_Connection * ) = 0;

    inline void call_input(core::TaskEvent_Connection * ev) override { on_connection(ev); }

    std::string toString() const { return "NO IMPLEMENTED"; }
};

class TaskInput_OnModification : public virtual TaskInput_onEvent<TaskEvent_Modification>,
                                 public virtual TaskInput_onEvent<TaskEvent_Connection>,
                                 public virtual TaskInput_onEvent<TaskEvent_Disconnection> {
public:

    TaskInput_OnModification()
    : m_executing(false) {}

    virtual ~TaskInput_OnModification() {
        auto input = m_inputs_data_link;
        for(auto it=input.cbegin();it!=input.cend();it++)
            delInput(*it);
    }

    void addInputModification(const std::list<BaseConnectable *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            addInput(*it);
        }
    }

    void addInput(BaseConnectable * in) {
        m_inputs_data_link.insert(in);
        in->allocator()->add_delete_callback(this,[this,in](){ delInput(in); });
    }

    void delInput(BaseConnectable * in) {
        in->del_input_on_event(typeid(TaskEvent_Modification), this);
        m_inputs_data_link.erase(in);
    }

    virtual void on_modification(core::TaskEvent_Modification * ) = 0;

    void install() {
       for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
           (*it)->add_input_on_event(typeid(TaskEvent_Modification), this);
           (*it)->signal_connection.add_input_on_event(this);
           (*it)->signal_disconnection.add_input_on_event(this);
       }
    }

    void uninstall() {
        for(auto it=m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            (*it)->del_input_on_event(typeid(TaskEvent_Modification), this);
            (*it)->signal_connection.del_input_on_event(this);
            (*it)->signal_disconnection.del_input_on_event(this);
        }
    }

    inline void call_input(core::TaskEvent_Modification * ev) override {
        if (m_executing) {
            std::cerr << "It seems that there is a loop in the calling function... abort !" << std::endl;
            return;
        }
        auto r = helper::AdvancedTimer::stepBegin(getName());
        m_executing = true;
        stepExecCount();
        on_modification(ev);
        m_executing = false;
        helper::AdvancedTimer::stepEnd(r);
    }

    inline void call_input(core::TaskEvent_Disconnection * ev) override {
        BaseConnectable * link = dynamic_cast<BaseConnectable*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->del_input_on_event(typeid(TaskEvent_Modification), this);
    }

    inline void call_input(core::TaskEvent_Connection * ev) override {
        BaseConnectable * link = dynamic_cast<BaseConnectable*>(ev->getSrc());
        if (!link) return;

        auto it = m_inputs_data_link.find(link);
        if (it==m_inputs_data_link.cend()) return;

        ev->getDst()->add_input_on_event(typeid(TaskEvent_Modification), this);
    }

    std::string toString() const {
        std::string res;
        for (auto it = m_inputs_data_link.cbegin();it!=m_inputs_data_link.cend();it++) {
            if (it!=m_inputs_data_link.cbegin()) res+=", ";
            // res+="@";
            res+=(*it)->getName();
        }
        return res;
    }

protected:
    std::set<BaseConnectable*> m_inputs_data_link;
    bool m_executing;
};


class TaskInput_OnParamModification : public virtual TaskInput_onEvent<TaskEvent_ParamModification> {
public:

    virtual void on_modification(TaskEvent_ParamModification * ) = 0;

    void install() {
        std::cout << "TaskInput_OnParamModification install" << std::endl;
    }

    void uninstall() {

    }

    void addInputsParamsModification(const std::list<BaseParams *>& inputs) {
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            addInput(*it);
        }
    }

    void addInput(BaseParams * /*in*/) {

    }




    inline void call_input(core::TaskEvent_ParamModification * p) override { on_modification(p); }

    std::string toString() const { return "NO IMPLEMENTED"; }

protected:
    std::set<BaseParams*> m_params;
    bool m_executing;
};

class TaskInput_OnTaskValidation : public virtual TaskInput_onEvent<TaskEvent_TaskValidation>,
                                   public SignalContainer  {
public:

    Signal<TaskEvent_TaskValidation> signal_task_validation;

    TaskInput_OnTaskValidation() {
        addSignal(&signal_task_validation);
        add_input_on_event(typeid(TaskEvent_TaskValidation),this);
    }

    virtual ~TaskInput_OnTaskValidation() {
        del_input_on_event(typeid(TaskEvent_TaskValidation),this);
    }

    virtual void on_validation(core::TaskEvent_TaskValidation * ) = 0;

    void install() {
        signal_task_validation.notify_event(this); }

    void uninstall() {}

    inline void call_input(core::TaskEvent_TaskValidation * ev) override { on_validation(ev); }

    std::string toString() const { return "TaskInput_OnTaskValidation"; }
};

class TaskInput_OnTaskInvalidation : public virtual TaskInput_onEvent<TaskEvent_TaskInvalidation>,
                                     public SignalContainer  {
public:

    Signal<TaskEvent_TaskInvalidation> signal_task_invalidation;

    TaskInput_OnTaskInvalidation() {
        addSignal(&signal_task_invalidation);
        add_input_on_event(typeid(TaskEvent_TaskInvalidation),this);
    }

    virtual ~TaskInput_OnTaskInvalidation() {
        del_input_on_event(typeid(TaskEvent_TaskInvalidation),this);
    }

    virtual void on_invalidation(core::TaskEvent_TaskInvalidation * ) = 0;

    void install() {}

    void uninstall() { signal_task_invalidation.notify_event(this); }

    inline void call_input(core::TaskEvent_TaskInvalidation * ev) override { on_invalidation(ev); }

    std::string toString() const { return "NO IMPLEMENTED"; }
};

class TaskInput_OnSignalModification : public virtual TaskInput_onEvent<TaskEvent_Modification> {
public:

    virtual void on_signal(core::TaskEvent_Modification * ) = 0;

    void install() {
        std::cout << "TaskInput_OnSignalModification install" << std::endl;
    }

    void uninstall() {

    }

    inline void call_input(core::TaskEvent_Modification * ev) override { on_signal(ev); }

    std::string toString() const { return "NO IMPLEMENTED"; }
};



template<class T>
class TaskInput_OnSignal : public virtual TaskInput_onEvent<T> {
public:

    virtual void on_signal(T * ) = 0;

    void install() {
        std::cout << "TaskInput_OnSignal install" << std::endl;
    }

    void uninstall() {

    }

    inline void call_input(T * ev) override { on_signal(ev); }

    std::string toString() const { return "NO IMPLEMENTED"; }
};

class TaskInput_OnAnySignal : public virtual TaskInput_onEvent<TaskEvent> {
public:

    virtual void on_signal() = 0;

    void install() {
        std::cout << "TaskInput_OnAnySignal install" << std::endl;
    }

    void uninstall() {

    }

    inline void call_input(core::TaskEvent * ) override { on_signal(); }

    std::string toString() const { return "NO IMPLEMENTED"; }
};


template <typename... Ts>
class TaskInput : public virtual BaseLocalTask, public virtual BaseTaskInput, public virtual Ts... { // héritage multiple sur le pack Ts
public:

    virtual ~TaskInput() {
        unintall_inputs_on_links();
    }

    void intall_inputs_on_links() override {
        // Appelle TS::install() pour chaque type dans Ts...
        (Ts::install(), ...);
    }

    void unintall_inputs_on_links() override {
        // Appelle TS::uninstall() pour chaque type dans Ts...
        (Ts::uninstall(), ...);
    }

    BaseTaskInput * asInput() override { return this; }

    unsigned size() const override { return sizeof...(Ts); }

    const std::type_info& type(unsigned i) const override {
        const std::type_info* result = &typeid(void);
        std::size_t index = 0;
        // Fold over pack using comma operator, with if inside
        ((index == i ? (result = &typeid(Ts), void()) : void(), ++index), ...);
        return *result;
    }

    std::string toString(unsigned i) const override {
        std::string result = "???";  // default
        std::size_t index = 0;
        // Fold over pack using comma operator, with if inside
        ((index == i ? (result = static_cast<const Ts*>(this)->toString(), void()) : void(), ++index), ...);
        return result;
    }

    const void * ptr(unsigned i) const override {
        const void * result = nullptr;
        std::size_t index = 0;
        // Fold over pack using comma operator, with if inside
        ((index == i ? (result = static_cast<const Ts*>(this), void()) : void(), ++index), ...);
        return result;
    }
};


}

namespace assist {

typedef core::TaskInput_OnModification TaskInput_OnModification;
typedef core::TaskInput_OnTaskValidation TaskInput_OnTaskValidation;
typedef core::TaskInput_OnAnySignal TaskInput_OnAnySignal;

}






/*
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

                t->del_input_on_event(typeid(T), task);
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

*/
