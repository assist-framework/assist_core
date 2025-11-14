#pragma once

#include "assist/core/helper/Cast.h"
#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <memory>
#include <list>
#include <variant>
#include <unordered_set>

#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/Base.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {

class Connectable_TaskInput {
public:
    inline bool canConnect(BaseSignal* sig) const {
        for(auto const& func : m_can_connect_callbacks) 
            if(std::invoke(func, sig))
                return true;
        return false;
    }
    inline void connect(BaseSignal* sig) {
        for(auto const& func : m_connect_callbacks)
            std::invoke(func, sig);
    }
    inline void disconnect(BaseSignal* sig) {
        for(auto const& func : m_disconnect_callbacks)
            std::invoke(func, sig);
    }

    std::unordered_set<SignalContainer*> const& get_connection() const {
        return m_links;
    }

protected:
    std::unordered_set<SignalContainer*> m_links;

    inline void registerCanConnect(std::function<bool(BaseSignal*)> && can_connect) {
        m_can_connect_callbacks.push_back(can_connect);
    }
    inline void registerConnect(std::function<void(BaseSignal*)> && connect) {
        m_connect_callbacks.push_back(connect);
    }
    inline void registerDisconnect(std::function<void(BaseSignal*)> && disconnect) {
        m_disconnect_callbacks.push_back(disconnect);
    }

private:
    /// Callback system to avoid compilation problem due to diamond inheritance when one task listen to multiple signal
    std::vector<std::function<bool(BaseSignal*)>> m_can_connect_callbacks;
    std::vector<std::function<void(BaseSignal*)>> m_connect_callbacks;
    std::vector<std::function<void(BaseSignal*)>> m_disconnect_callbacks;
};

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

    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataLinkInOut*, BaseDataOut*, BaseParams*>;

    TaskInput_OnModification()
    : m_executing(false) {}

    virtual ~TaskInput_OnModification() {
        auto in = m_inputs_data_link_in;
        for (auto* link : in) delInput(link);

        auto inout = m_inputs_data_link_inout;
        for (auto* link : inout) delInput(link);

        auto data = m_inputs_data_out;
        for (auto* link : data) delInput(link);
    }


    virtual void on_modification(core::TaskEvent_Modification * ) = 0;

    void addInputModification(const std::list<LinkVariant> & links) {
        for (const auto& v : links) {
            std::visit([this](auto* link) { addInput(link); }, v);
        }
    }

    void addInput(BaseDataLinkIn * link) {
        m_inputs_data_link_in.insert(link);
        link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
    }

    void addInput(BaseParams * link) {
        m_inputs_params[link] = 0;
        link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
    }

    void addInput(BaseDataLinkInOut * link) {
        m_inputs_data_link_inout.insert(link);
        link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
    }

    void addInput(BaseDataOut * link) {
        m_inputs_data_out.insert(link);
        link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
    }

    void delInput(BaseDataLinkIn * link) {
        link->allocator()->del_delete_callback(this);
        m_inputs_data_link_in.erase(link);
        link->signal_connection.add_input_on_event(this);
        link->signal_disconnection.add_input_on_event(this);
        uninstall_input(link,link->getLinked());
    }

    void delInput(BaseParams * link) {
        link->allocator()->del_delete_callback(this);
        if (m_inputs_params[link])
            link->del_callback(m_inputs_params[link]);
        m_inputs_params.erase(link);
    }


    void delInput(BaseDataLinkInOut * link) {
        link->allocator()->del_delete_callback(this);
        m_inputs_data_link_inout.erase(link);
        uninstall_input(link);
    }

    void delInput(BaseDataOut * link) {
        link->allocator()->del_delete_callback(this);
        m_inputs_data_out.erase(link);
        uninstall_input(link);
    }

    void install() {
       for(auto link : m_inputs_data_link_in) {
           link->signal_connection.add_input_on_event(this);
           link->signal_disconnection.add_input_on_event(this);
           install_input(link,link->getLinked());
       }
       for(auto link : m_inputs_data_link_inout) {
           install_input(link);
       }
       for(auto link : m_inputs_data_out) {
           install_input(link);
       }
       for(auto it = m_inputs_params.begin();it!=m_inputs_params.end();it++) {
           BaseParams * param = it->first;
           size_t cb = param->add_callback([this,param]() {
               TaskEvent_Modification ev(param);
               call_input(&ev);
           });

           it->second = cb;
        }
    }

    void uninstall() {
        //Warning ! uninstall is called after requirement ==> this means that the input link is not anymore connected
        //The following loop will not uninstall the signal since link->getLinked() = NULL (It's juste here for consistency)
        //That means that the input is still listening for connections. Therefore we will be notifyed opf disconnections and we can get the disonnected pin from the event
        for(auto link : m_inputs_data_link_in) {
            uninstall_input(link,link->getLinked());
        }
        for(auto link : m_inputs_data_link_inout) {
            uninstall_input(link);
        }
        for(auto link : m_inputs_data_out) {
            uninstall_input(link);
        }
        for(auto it = m_inputs_params.begin();it!=m_inputs_params.end();it++) {
            it->first->del_callback(it->second);
            it->second = 0;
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
        if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getSrc())) {
            if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                uninstall_input(link,ev->getDst());
                return;
            }
        }

        if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getDst())) {
            if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                uninstall_input(link,ev->getSrc());
                return;
            }
        }

    }

    inline void call_input(core::TaskEvent_Connection * ev) override {
        if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getSrc())) {
            if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                install_input(link,ev->getDst());
                return;
            }
        }

        if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getDst())) {
            if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                install_input(link,ev->getSrc());
                return;
            }
        }
    }

    std::string toString() const {
        std::string res = "[";
        for (auto* link : m_inputs_data_link_in) res += std::string(link->getName()) + " ";
        for (auto* link : m_inputs_data_link_inout) res += std::string(link->getName()) + " ";
        for (auto* link : m_inputs_data_out) res += std::string(link->getName()) + " ";
        res += "]";
        return res;
    }

    const char * getInputName() const { return "modification"; }

protected:
    std::set<BaseDataLinkIn*> m_inputs_data_link_in;
    std::set<BaseDataLinkInOut*> m_inputs_data_link_inout;
    std::set<BaseDataOut*> m_inputs_data_out;
    std::map<BaseParams*,size_t> m_inputs_params;
    bool m_executing;


    inline void install_input(BaseDataLinkIn * /*link*/, BaseConnectable * linked) {
        if (linked==NULL) return;
        for (auto it=linked->getSignals().cbegin();it!=linked->getSignals().cend();it++) {
            if ((*it)->getTypeInfo() == typeid(TaskEvent_Modification)) {
                (*it)->add_input_on_event(this);
            }
        }
    }

    inline void uninstall_input(BaseDataLinkIn * link, BaseConnectable * linked) {
        if (!isValid()) {
            link->signal_connection.del_input_on_event(this);
            link->signal_disconnection.del_input_on_event(this);
        }

        if (linked==NULL) return;
        for (auto it=linked->getSignals().cbegin();it!=linked->getSignals().cend();it++) {
            if ((*it)->getTypeInfo() == typeid(TaskEvent_Modification)) {
                (*it)->del_input_on_event(this);
            }
        }
    }

    inline void install_input(BaseDataLinkInOut * link) {
        link->signal_modification.add_input_on_event(this);
    }

    inline void uninstall_input(BaseDataLinkInOut * link) {
        link->signal_modification.del_input_on_event(this);
    }

    inline void install_input(BaseDataOut * link) {
        link->signal_modification.add_input_on_event(this);
    }

    inline void uninstall_input(BaseDataOut * link) {
        link->signal_modification.del_input_on_event(this);
    }


};

class TaskInput_OnTaskValidation : public virtual TaskInput_onEvent<TaskEvent_TaskValidation> {
public:

    virtual void on_validation(core::TaskEvent_TaskValidation * ) {}

    void install() {
        TaskEvent_TaskValidation ev(this);
        on_validation(&ev);
    }

    void uninstall() {}

    inline void call_input(core::TaskEvent_TaskValidation * ev) override { on_validation(ev); }

    std::string toString() const { return "TaskInput_OnTaskValidation"; }

    const char * getInputName() const { return "task_validation"; }
};

class TaskInput_OnTaskInvalidation : public virtual TaskInput_onEvent<TaskEvent_TaskInvalidation> {
public:

    virtual void on_invalidation(core::TaskEvent_TaskInvalidation * ) = 0;

    void install() {}

    void uninstall() {
        TaskEvent_TaskInvalidation ev(this);
        on_invalidation(&ev);
    }

    inline void call_input(core::TaskEvent_TaskInvalidation * ev) override { on_invalidation(ev); }

    std::string toString() const { return "NO IMPLEMENTED"; }

    const char * getInputName() const { return "task_invalidation"; }
};

class TaskInput_OnBaseSignal {};

template<class T>
class TaskInput_OnSignal : public virtual TaskInput_onEvent<T>, public virtual Connectable_TaskInput, public TaskInput_OnBaseSignal {
public:

    TaskInput_OnSignal() {
        m_signal_name = "signal";

        registerCanConnect([](BaseSignal* sig){
            return dynamic_cast<Signal<T>*>(sig);
        });

        registerConnect([this](BaseSignal* sig) {
            if(canConnect(sig)) {
                m_links.insert(sig->getOwner());
                if(BaseLocalTask::isValid())
                    sig->add_input_on_event(this);
            }
        });

        registerDisconnect([this](BaseSignal* sig) {
            m_links.erase(sig->getOwner());
            sig->del_input_on_event(this);
        });
    }

    virtual void on_signal(T * ) = 0;

    void install() {
        std::cout << "TaskInput_OnSignal install" << std::endl;
        for(SignalContainer* link : m_links) {
            for(BaseSignal* sig : link->getSignals()) {
                if(sig->getTypeInfo() == typeid(TaskInput_onEvent<T>))
                    sig->add_input_on_event(this);
            }
        }
    }

    void uninstall() {
        for(SignalContainer* link : m_links) {
            for(BaseSignal* sig : link->getSignals()) {
                if(sig->getTypeInfo() == typeid(TaskInput_onEvent<T>))
                    sig->del_input_on_event(this);
            }
        }
    }

    inline void call_input(T * ev) override { on_signal(ev); }

    std::string toString() const { return "NO IMPLEMENTED"; }

    const char * getInputName() const { return m_signal_name.c_str(); }

    void setSignalName(const std::string & name) { m_signal_name = name; }

private:
    std::string m_signal_name;
};

class TaskInput_OnAnySignal : public virtual TaskInput_onEvent<TaskEvent>, public virtual Connectable_TaskInput {
public:

    TaskInput_OnAnySignal() {
        m_any_signal_name = "any_signal";

        registerCanConnect([](BaseSignal* /*sig*/) {
            return true;
        });

        registerConnect([this](BaseSignal* sig){
            m_links.insert(sig->getOwner());
            if(isValid())
                sig->add_input_on_event(this);
        });
        
        registerDisconnect([this](BaseSignal* sig) {
            m_links.erase(sig->getOwner());
            sig->del_input_on_event(this);
        });
    }

    virtual void on_any_signal() = 0;

    void install() {
        std::cout << "TaskInput_OnAnySignal install" << std::endl;
        for(SignalContainer* link : m_links) {
            for(BaseSignal* sig : link->getSignals()) {
                sig->add_input_on_event(this);
            }
        }
    }

    void uninstall() {
        for(SignalContainer* link : m_links) {
            for(BaseSignal* sig : link->getSignals()) {
                sig->del_input_on_event(this);
            }
        }
    }

    inline void call_input(core::TaskEvent * ) override { on_any_signal(); }

    std::string toString() const { return "NO IMPLEMENTED"; }

    const char * getInputName() const { return m_any_signal_name.c_str(); }

    void setAnySignalName(const std::string & name) { m_any_signal_name = name; }

private:
    std::string m_any_signal_name;
};


template <typename... Ts>
class TaskInput : public virtual BaseLocalTask, public virtual BaseTaskInput, public virtual Ts... { // héritage multiple sur le pack Ts
public:

    TaskInput()
    : BaseLocalTask()
    , Ts()... 
    {
        if(isValid())
            install_inputs_on_links();
    }

    virtual ~TaskInput() {
        uninstall_inputs_on_links();
    }

    
    void install_inputs_on_links() override {
        // Appelle TS::install() pour chaque type dans Ts...
        (Ts::install(), ...);
    }

    void uninstall_inputs_on_links() override {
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

    BaseLocalTask * getFromName(const std::string & name) override {
        BaseLocalTask * result = nullptr;
        ((name == static_cast<Ts*>(this)->getInputName()
            ? (result = static_cast<Ts*>(this), void())
            : void()), ...);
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
