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
#include <typeindex>

#include <assist/core/model/links/Signals.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/Base.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {


class TaskInput_OnModification {
public:

    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataLinkInOut*, BaseDataOut*, BaseParams*>;
    // typedef void (*Trampoline)(void*, core::TaskEvent_Modification*);

    class Policy : public virtual BaseTaskInput {
    public:

        Policy(Trampoline<core::TaskEvent_Modification> func,void * call)
        : m_trampoline_call(call)
        , m_trampoline_modification(func) {
            m_trampoline_connection = make_trampoline<&Policy::connection>();
            m_trampoline_disconnection = make_trampoline<&Policy::disconnection>();
        }
        
        Policy(Trampoline<core::TaskEvent_Modification> func,void * call, const std::list<LinkVariant> & links)
        : m_trampoline_call(call)
        , m_trampoline_modification(func) {
            m_trampoline_connection = make_trampoline<&Policy::connection>();
            m_trampoline_disconnection = make_trampoline<&Policy::disconnection>();
            addInputModification(links);
        }

        template<typename ...LinkVariantList>
        Policy(Trampoline<core::TaskEvent_Modification> func,void * call, LinkVariantList const&... links)
        : m_trampoline_call(call)
        , m_trampoline_modification(func) {
            m_trampoline_connection = make_trampoline<&Policy::connection>();
            m_trampoline_disconnection = make_trampoline<&Policy::disconnection>();
            addInputModification({links...});
        }

        virtual ~Policy() {
            auto in = m_inputs_data_link_in;
            for (auto& link : in) delInput(link);

            auto inout = m_inputs_data_link_inout;
            for (auto& link : inout) delInput(link);

            auto data = m_inputs_data_out;
            for (auto& link : data) delInput(link);
        }

        void addInputModification(const std::list<LinkVariant> & links) {
            // if (getTask() && getTask()->isValid()) {
                for (const auto& v : links) {
                    std::visit([this](auto* link) { addInput(link); }, v);
                }
            // } else {
            //     for (const auto& v : links) {
            //         m_to_install.push_back(v);
            //     }
            // }
        }

        void addInput(BaseDataLinkIn * link) {
            m_inputs_data_link_in.insert(link);
            link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
        }

        void addInput(BaseParams * link) {
            m_inputs_params.insert(link);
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
            link->signal_connection.del_input_on_event(m_trampoline_connection);
            link->signal_disconnection.del_input_on_event(m_trampoline_disconnection);
            uninstall_input(link,link->getLinked());
        }

        void delInput(BaseParams * link) {
            link->allocator()->del_delete_callback(this);
            m_inputs_params.erase(link);
            uninstall_input(link);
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

        void install() override {
            // if (m_to_install.size()) {
            //     addInputModification(m_to_install);
            //     m_to_install.clear();
            // }

            for(auto & link : m_inputs_data_link_in) {
               link->signal_connection.add_input_on_event(this,m_trampoline_connection,this);
               link->signal_disconnection.add_input_on_event(this,m_trampoline_disconnection,this);
               install_input(link,link->getLinked());
            }
            for(auto & link : m_inputs_data_link_inout) {
               install_input(link);
            }
            for(auto & link : m_inputs_data_out) {
               install_input(link);
            }
            for(auto & link : m_inputs_data_out) {
               install_input(link);
            }
        }

        void uninstall() override {
            //Warning ! uninstall is called after requirement ==> this means that the input link is not anymore connected
            //The following loop will not uninstall the signal since link->getLinked() = NULL (It's juste here for consistency)
            //That means that the input is still listening for connections. Therefore we will be notifyed opf disconnections and we can get the disonnected pin from the event
            // for(auto link : m_inputs_data_link_in) {
            //     uninstall_input(link,link->getLinked());
            // }
            for(auto & link : m_inputs_data_link_inout) {
                uninstall_input(link);
            }
            for(auto & link : m_inputs_data_out) {
                uninstall_input(link);
            }
            for(auto & link : m_inputs_params) {
                uninstall_input(link);
            }
        }

        std::string toString() const {
            std::string res = "[";
            for (const auto& link : m_inputs_data_link_in) res += std::string(link->getName()) + " ";
            for (const auto& link : m_inputs_data_link_inout) res += std::string(link->getName()) + " ";
            for (const auto& link : m_inputs_data_out) res += std::string(link->getName()) + " ";
            res += "]";
            return res;
        }

        const char * getName() const override { return "modification"; }

        const std::type_info& typeInfo() const override { return typeid(TaskInput_OnModification); }

    protected:
        // std::list<LinkVariant> m_to_install;
        std::set<BaseDataLinkIn*> m_inputs_data_link_in;
        std::set<BaseDataLinkInOut*> m_inputs_data_link_inout;
        std::set<BaseDataOut*> m_inputs_data_out;
        std::set<BaseParams*> m_inputs_params;
        void * m_trampoline_call;
        Trampoline<core::TaskEvent_Modification> m_trampoline_modification;
        Trampoline<core::TaskEvent_Connection> m_trampoline_connection;
        Trampoline<core::TaskEvent_Disconnection> m_trampoline_disconnection;

        inline void install_input(BaseDataLinkIn * /*link*/,BaseConnectable * linked) {
            if (linked==NULL) return;
            for (auto it=linked->getSignals().cbegin();it!=linked->getSignals().cend();it++) {
                if (auto sig = dynamic_cast<Signal<TaskEvent_Modification>*>(*it)) {
                    sig->add_input_on_event(this, m_trampoline_modification, m_trampoline_call);
                }
            }
        }

        inline void uninstall_input(BaseDataLinkIn * link, BaseConnectable * linked) {
            if (!getTask()->isValid()) {
                link->signal_connection.del_input_on_event(m_trampoline_connection);
                link->signal_disconnection.del_input_on_event(m_trampoline_disconnection);
            }

            if (linked==NULL) return;
            for (auto it=linked->getSignals().cbegin();it!=linked->getSignals().cend();it++) {
                if (auto sig = dynamic_cast<Signal<TaskEvent_Modification>*>(*it)) {
                    sig->del_input_on_event(m_trampoline_modification);
                }
            }
        }

        template<class T>
        inline void install_input(T * link) {
            link->signal_modification.add_input_on_event(this, m_trampoline_modification, m_trampoline_call);
        }

        template<class T>
        inline void uninstall_input(T * link) {
            link->signal_modification.del_input_on_event(m_trampoline_modification);
        }

        void disconnection(core::TaskEvent_Disconnection * ev) {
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

        void connection(core::TaskEvent_Connection * ev) {
            if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getSrc())) {
                if (m_inputs_data_link_in.find(link) != m_inputs_data_link_in.cend()) {
                    install_input(link,ev->getDst());
                    return;
                }
            }

            if (auto link = dynamic_cast<BaseDataLinkIn*>(ev->getDst())) {
                auto it = m_inputs_data_link_in.find(link);
                if (it != m_inputs_data_link_in.cend()) {
                    install_input(link,ev->getSrc());
                    return;
                }
            }
        }


        // void setTask(core::BaseLocalTask * t) {
        //     m_task = t;
        //     addInputModification(m_to_install);
        //     m_to_install.clear();
        // }

    };

    virtual void on_modification(core::TaskEvent_Modification * ) = 0;

    inline void addInputModification(const std::list<LinkVariant> & links) {
        m_policy.addInputModification(links);
    }

    inline void addInput(BaseDataLinkIn * link) { m_policy.addInput(link); }

    inline void addInput(BaseParams * link) { m_policy.addInput(link); }

    inline void addInput(BaseDataLinkInOut * link) { m_policy.addInput(link); }

    inline void addInput(BaseDataOut * link) { m_policy.addInput(link); }

    inline void delInput(BaseDataLinkIn * link) { m_policy.delInput(link); }

    inline void delInput(BaseParams * link) { m_policy.delInput(link); }

    inline void delInput(BaseDataLinkInOut * link) { m_policy.delInput(link); }

    inline void delInput(BaseDataOut * link) { m_policy.delInput(link); }

    TaskInput_OnModification()
    : m_policy(make_trampoline<&TaskInput_OnModification::on_modification>(),this)
    {}

    TaskInput_OnModification(const std::list<LinkVariant> & links)
    : TaskInput_OnModification()
    {
        addInputModification(links);
    }

    Policy * getPolicy() { return &m_policy; }

private:
    Policy m_policy;
};

class TaskInput_OnTaskValidation  {
public:

    typedef void (*Trampoline)(void*, core::TaskEvent_TaskValidation*);

    class Policy : public virtual BaseTaskInput {
    public:

        Policy(Trampoline func,void * call)
        : m_trampoline_function(func)
        , m_trampoline_call(call) {}

        void install() {
            TaskEvent_TaskValidation ev(getTask());
            m_trampoline_function(m_trampoline_call,&ev);
        }

        void uninstall() {}

        std::string toString() const { return "TaskInput_OnTaskValidation"; }

        const char * getName() const override { return "task_validation"; }

        const std::type_info& typeInfo() const override { return typeid(TaskInput_OnTaskValidation); }

    private:
        Trampoline m_trampoline_function;
        void * m_trampoline_call;
    };

    virtual void on_validation(core::TaskEvent_TaskValidation * ) {}

    TaskInput_OnTaskValidation()
    : m_policy(make_trampoline<&TaskInput_OnTaskValidation::on_validation>(),this)
    {}

    Policy * getPolicy() { return &m_policy; }

private:
    Policy m_policy;

};

class TaskInput_OnTaskInvalidation {
public:

    typedef void (*Trampoline)(void*, core::TaskEvent_TaskInvalidation*);

    class Policy : public virtual BaseTaskInput {
    public:

        Policy(Trampoline func,void * call)
        : m_trampoline_function(func)
        , m_trampoline_call(call) {}

        void install() {}

        void uninstall() {
            TaskEvent_TaskInvalidation ev(getTask());
            m_trampoline_function(m_trampoline_call,&ev);
        }

        std::string toString() const { return "NO IMPLEMENTED"; }

        const char * getName() const override { return "task_invalidation"; }

        inline std::string getName() { return std::string(getTask()->getName()) + "::task_invalidation"; }

        const std::type_info& typeInfo() const override { return typeid(TaskInput_OnTaskInvalidation); }

    private:
        Trampoline m_trampoline_function;
        void * m_trampoline_call;
    };

    virtual void on_invalidation(core::TaskEvent_TaskInvalidation * ) = 0;

    TaskInput_OnTaskInvalidation()
    : m_policy(make_trampoline<&TaskInput_OnTaskInvalidation::on_invalidation>(),this)
    {}

    Policy * getPolicy() { return &m_policy; }
private:
    Policy m_policy;
};

template<class T>
class TaskInput_OnInternalSignal {
public:

    typedef void (*Trampoline)(void*, T*);

    class Policy : public BaseTaskInput {
    public:
        Policy(const char * name, Trampoline func,void * call)
        : m_signal_name(name)
        , m_trampoline_function(func)
        , m_trampoline_call(call)
        {}

        template<typename... SignalList_t>
        Policy(const char * name, Trampoline func,void * call, 
            SignalList_t ... internal_signals)
        : m_signal_name(name)
        , m_trampoline_function(func)
        , m_trampoline_call(call)
        {
            addInternalInput({internal_signals...});
        }

        void install() override {
            for(Signal<T>* signal : m_signals) {
                signal->add_input_on_event(this,m_trampoline_function,m_trampoline_call);
            }
        }

        void uninstall() override {
            for(Signal<T>* signal : m_signals) {
                signal->del_input_on_event(m_trampoline_function);
            }
        }

        inline void addInternalInput(std::vector<Signal<T>*> && internal_signals) {
            if(getTask()) {
                for(Signal<T>* sig : internal_signals) {
                    m_signals.push_back(sig);
                    if(getTask()->isValid()) {
                        sig->add_input_on_event(this, m_trampoline_function, m_trampoline_call);
                    }
                }
            } else {
                m_to_install = std::move(internal_signals);
            }
        }

        void setTask(BaseLocalTask* task) override {
            m_task = task;
            addInternalInput(std::move(m_to_install));
            m_to_install.clear();
            getTask()->updateValidity();
        }

        std::string toString() const override { return "NO IMPLEMENTED"; }

        const char * getName() const override { return m_signal_name.c_str(); }

        const std::type_info& typeInfo() const override { return typeid(TaskInput_OnInternalSignal<T>); }

    private:
        std::string m_signal_name;
        std::vector<Signal<T>*> m_to_install;
        std::vector<Signal<T>*> m_signals;

        Trampoline m_trampoline_function;
        void * m_trampoline_call;

    };

    TaskInput_OnInternalSignal(const char * name)
    : m_policy(name,make_trampoline<&TaskInput_OnInternalSignal::on_internal_signal>(),this)
    {}

    Policy * getPolicy() { return &m_policy; }

    inline void addInternalInput(std::initializer_list<std::reference_wrapper<Signal<T>>> const& internal_signals) {
        m_policy.addInternalInput(internal_signals);
    }

    virtual void on_internal_signal(T * ev) = 0;

private:

    Policy m_policy;
};

// TODO : Rename to TaskInput_ExternalInput or something like this, since not all signal should inherit this class,
//        and maybe in the future, a connectable input will not be a signal
class TaskInput_OnBaseSignal : public virtual BaseTaskInput {
public:
    virtual bool canConnect(BaseSignalOut * sig) = 0;
    virtual bool canConnect(BaseDataSignal * node) = 0;
    
    void connect(BaseSignalOut * sig) {
        m_linked_signals.push_back(sig);
        do_connect(sig);
    }
    void connect(BaseDataSignal * node) {
        m_linked_datas.push_back(node);
        do_connect(node);
    }
    
    void disconnect(BaseSignalOut * sig) {
        // the vector is small and order doesn't matter
        auto it = std::find(m_linked_signals.begin(), m_linked_signals.end(), sig);
        (*it) = m_linked_signals.back();
        m_linked_signals.pop_back();

        do_disconnect(sig);
    }
    void disconnect(BaseDataSignal * node) {
        // the vector is small and order doesn't matter
        auto it = std::find(m_linked_datas.begin(), m_linked_datas.end(), node);
        (*it) = m_linked_datas.back();
        m_linked_datas.pop_back();

        do_disconnect(node);
    }

    inline std::vector<BaseSignalOut*> const& get_linked_signals() const {
        return m_linked_signals;
    }
    inline std::vector<BaseDataSignal*> const& get_linked_datas() const {
        return m_linked_datas;
    }

    bool isConnected(BaseDataSignal * node) {
        auto it = std::find(m_linked_datas.cbegin(), m_linked_datas.cend(), node);
        return it!=m_linked_datas.cend();
    }

    bool isConnected(BaseSignalOut * node) {
        auto it = std::find(m_linked_signals.cbegin(), m_linked_signals.cend(), node);
        return it!=m_linked_signals.cend();
    }

protected:
    virtual void do_connect(BaseSignalOut *) = 0;
    virtual void do_connect(BaseDataSignal *) = 0;

    virtual void do_disconnect(BaseSignalOut *) = 0;
    virtual void do_disconnect(BaseDataSignal *) = 0;

    std::vector<BaseSignalOut*> m_linked_signals;
    std::vector<BaseDataSignal*> m_linked_datas;
};

template<class T>
class TaskInput_OnSignal {
public:

    typedef void (*Trampoline)(void*, T*);

    class Policy : public TaskInput_OnBaseSignal {
    public:

        Policy(const char * name, Trampoline func,void * call)
        : m_signal_name(name)
        , m_trampoline_function(func)
        , m_trampoline_call(call) {

        }

        bool canConnect(BaseSignalOut * sig) override {
            return dynamic_cast<Signal<T>*>(sig->getSignal());
        }
        bool canConnect(BaseDataSignal * node) override {
            for(BaseSignal* sig : node->getSignals())
                if(dynamic_cast<Signal<T>*>(sig))
                    return true;
            return false;
        }

        void do_connect(BaseSignalOut * signal) override {
            Signal<T>* sig = dynamic_cast<Signal<T>*>(signal->getSignal());
            if (sig == NULL) return;

            signal->allocator()->add_delete_callback(this,[this, signal, sig]{
                sig->del_input_on_event(m_trampoline_function);
                signal->allocator()->del_delete_callback(this);
            });

            if(getTask()->isValid()) {
                sig->add_input_on_event(this,m_trampoline_function,m_trampoline_call);
            }
        }
        void do_connect(BaseDataSignal * node) override {
            for(BaseSignal* signal : node->getSignals()) {
                Signal<T>* sig = dynamic_cast<Signal<T>*>(signal);
                if(!sig) return;

                if(getTask()->isValid()) {
                    sig->add_input_on_event(this,m_trampoline_function,m_trampoline_call);
                }
            }
            
            node->allocator()->add_delete_callback(this,[this, node]{
                node->allocator()->del_delete_callback(this);

                for(BaseSignal* sig : node->getSignals())
                    sig->del_input_on_event(m_trampoline_function);
            });
        }

        void do_disconnect(BaseSignalOut * signal) override {
            Signal<T>* sig = dynamic_cast<Signal<T>*>(signal->getSignal());
            if(!sig) return;
            
            signal->allocator()->del_delete_callback(this);
            sig->del_input_on_event(m_trampoline_function);
        }
        void do_disconnect(BaseDataSignal * node) override {
            for(BaseSignal* signal : node->getSignals()) {
                Signal<T>* sig = dynamic_cast<Signal<T>*>(signal);
                if(!sig) return;

                node->allocator()->del_delete_callback(this);
                sig->del_input_on_event(m_trampoline_function);
            }
        }

        void install() override {
            for(BaseSignalOut* signal : get_linked_signals()) {
                auto sig = dynamic_cast<Signal<T>*>(signal->getSignal());
                sig->add_input_on_event(this,m_trampoline_function,m_trampoline_call);
            }
        }

        void uninstall() override {
            for(BaseSignalOut* signal : get_linked_signals()) {
                auto sig = dynamic_cast<Signal<T>*>(signal->getSignal());
                sig->del_input_on_event(m_trampoline_function);
            }
        }

        std::string toString() const override { return "NO IMPLEMENTED"; }

        const char * getName() const override { return m_signal_name.c_str(); }

        const std::type_info& typeInfo() const override { return typeid(TaskInput_OnSignal<T>); }

    private:
        std::string m_signal_name;

        Trampoline m_trampoline_function;
        void * m_trampoline_call;
    };

    TaskInput_OnSignal(const char * name)
    : m_policy(name,make_trampoline<&TaskInput_OnSignal::on_signal>(),this)
    {}

    Policy * getPolicy() { return &m_policy; }

    virtual void on_signal(T * ev) = 0;

private:
    Policy m_policy;
};

class TaskInput_OnAnySignal {
public:
    typedef void (*Trampoline)(void*, TaskEvent*);

    class Policy : public TaskInput_OnBaseSignal {
    public:

        Policy(const char * name, Trampoline func,void * call)
        : m_any_signal_name(name)
        , m_trampoline_function(func)
        , m_trampoline_call(call) {}

        bool canConnect(BaseSignalOut *)  override {
            return true;
        }

        bool canConnect(BaseDataSignal *) override {
            return true;
        }

        void do_connect(BaseSignalOut * signal) override {
            BaseSignal* sig = signal->getSignal();

            signal->allocator()->add_delete_callback(this,[this, signal, sig]{
                sig->del_input_on_event(m_trampoline_function);
                signal->allocator()->del_delete_callback(this);
            });

            if(getTask()->isValid())
                sig->add_input_on_any_event(this,m_trampoline_function,m_trampoline_call);
        }

        void do_connect(BaseDataSignal * node) override {
            for(BaseSignal* sig : node->getSignals()) {
                if(getTask()->isValid())
                    sig->add_input_on_any_event(this,m_trampoline_function,m_trampoline_call);
            }

            node->allocator()->add_delete_callback(this,[this, node]{
                node->allocator()->del_delete_callback(this);

                for(BaseSignal* sig : node->getSignals())
                    sig->del_input_on_event(m_trampoline_function);
            });
        }

        void do_disconnect(BaseSignalOut * signal) override {
            BaseSignal* sig = signal->getSignal();
            signal->allocator()->del_delete_callback(this);
            sig->del_input_on_event(m_trampoline_function);
        }
        void do_disconnect(BaseDataSignal * node) override {
            for(BaseSignal* sig : node->getSignals()) {
                node->allocator()->del_delete_callback(this);
                sig->del_input_on_event(m_trampoline_function);
            }
        }

        void install() override {
            for(BaseSignalOut* signal : get_linked_signals()) {
                BaseSignal* sig = signal->getSignal();
                sig->add_input_on_any_event(this,m_trampoline_function,m_trampoline_call);
            }
        }

        void uninstall() override {
            for(BaseSignalOut* signal : get_linked_signals()) {
                BaseSignal* sig = signal->getSignal();
                sig->del_input_on_event(m_trampoline_function);
            }
        }

        std::string toString() const override { return "NO IMPLEMENTED"; }

        const char * getName() const override { return m_any_signal_name.c_str(); }

        const std::type_info& typeInfo() const override { return typeid(TaskInput_OnAnySignal); }

    private:
        std::string m_any_signal_name;

        Trampoline m_trampoline_function;
        void * m_trampoline_call;
    };

    TaskInput_OnAnySignal(const char * name)
    : m_policy(name,make_trampoline<&TaskInput_OnAnySignal::on_any_event>(),this)
    {}

    Policy * getPolicy() { return &m_policy; }

    virtual void on_any_signal() = 0;

private:
    Policy m_policy;

    void on_any_event(core::TaskEvent * ) { on_any_signal(); }
};

}

namespace assist {

typedef core::TaskInput_OnModification TaskInput_OnModification;
typedef core::TaskInput_OnTaskValidation TaskInput_OnTaskValidation;
typedef core::TaskInput_OnAnySignal TaskInput_OnAnySignal;

}
