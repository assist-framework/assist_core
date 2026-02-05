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


class TaskInput_OnModification : public virtual TaskPolicy {
public:

    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataLinkInOut*, BaseDataOut*, BaseParams*>;
    // typedef void (*Trampoline)(void*, core::TaskEvent_Modification*);

    class Policy : public virtual BaseTaskInput {
    public:

        Policy(Trampoline<core::TaskEvent_Modification> func)
        : m_trampoline_modification(func) {
            m_trampoline_connection = make_trampoline<&Policy::connection>(this);
            m_trampoline_disconnection = make_trampoline<&Policy::disconnection>(this);
        }
        
        Policy(Trampoline<core::TaskEvent_Modification> func,const std::list<LinkVariant> & links)
        : m_trampoline_modification(func) {
            m_trampoline_connection = make_trampoline<&Policy::connection>(this);
            m_trampoline_disconnection = make_trampoline<&Policy::disconnection>(this);
            addInputModification(links);
        }

        template<typename ...LinkVariantList>
        Policy(Trampoline<core::TaskEvent_Modification> func,LinkVariantList const&... links)
        : m_trampoline_modification(func) {
            m_trampoline_connection = make_trampoline<&Policy::connection>(this);
            m_trampoline_disconnection = make_trampoline<&Policy::disconnection>(this);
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
            if (getTask() == NULL) {
                m_to_install.insert(m_to_install.begin(), links.begin(), links.end());
            } else {
                for (const auto& v : links) {
                    std::visit([this](auto* link) { addInput(link); }, v);
                }
            }
        }

        void addInput(BaseDataLinkIn * link) {
            if (getTask() == NULL) {
                m_to_install.push_back(link);
            } else {
                m_inputs_data_link_in.insert(link);
                link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
            }
        }

        void addInput(BaseParams * link) {
            if (getTask() == NULL) {
                m_to_install.push_back(link);
            } else {
                m_inputs_params.insert(link);
                link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
            }
        }

        void addInput(BaseDataLinkInOut * link) {
            if (getTask() == NULL) {
                m_to_install.push_back(link);
            } else {
                m_inputs_data_link_inout.insert(link);
                link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
            }
        }

        void addInput(BaseDataOut * link) {
            if (getTask() == NULL) {
                m_to_install.push_back(link);
            } else {
                m_inputs_data_out.insert(link);
                link->allocator()->add_delete_callback(this,[this,link](){ delInput(link); });
            }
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
            if (m_to_install.size()) {
                addInputModification(m_to_install);
                m_to_install.clear();
            }

            for(auto & link : m_inputs_data_link_in) {
               install_input(link,link->getLinked());
               link->signal_connection.add_input_on_event(this,m_trampoline_connection);
               link->signal_disconnection.add_input_on_event(this,m_trampoline_disconnection);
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

        std::string toString() const override {
            std::string res = "[";
            for (const auto& link : m_inputs_data_link_in) res += std::string(link->getName()) + " ";
            for (const auto& link : m_inputs_data_link_inout) res += std::string(link->getName()) + " ";
            for (const auto& link : m_inputs_data_out) res += std::string(link->getName()) + " ";
            res += "]";
            return res;
        }

        const char * getName() const override { return "modification"; }

        const std::type_info& getTypeInfo() const override { return typeid(TaskInput_OnModification); }

    protected:
        std::list<LinkVariant> m_to_install;
        std::set<BaseDataLinkIn*> m_inputs_data_link_in;
        std::set<BaseDataLinkInOut*> m_inputs_data_link_inout;
        std::set<BaseDataOut*> m_inputs_data_out;
        std::set<BaseParams*> m_inputs_params;
        Trampoline<core::TaskEvent_Modification> m_trampoline_modification;
        Trampoline<core::TaskEvent_Connection> m_trampoline_connection;
        Trampoline<core::TaskEvent_Disconnection> m_trampoline_disconnection;

        inline void install_input(BaseDataLinkIn * /*link*/,BaseConnectable * linked) {
            if (linked==NULL) return;
            for (auto it=linked->getSignals().cbegin();it!=linked->getSignals().cend();it++) {
                if (auto sig = dynamic_cast<Signal<TaskEvent_Modification>*>(*it)) {
                    if (! sig->hasTrampolineInput(m_trampoline_modification))
                        sig->add_input_on_event(this, m_trampoline_modification);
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
            link->signal_modification.add_input_on_event(this, m_trampoline_modification);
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
    : m_policy(make_trampoline<&TaskInput_OnModification::on_modification>(this))
    {
        registerInput(&m_policy);
    }

    template<typename ...Args_t>
    TaskInput_OnModification(Args_t... args)
    : TaskInput_OnModification() {
        addInputModification({args...});
    }

    TaskInput_OnModification(const std::list<LinkVariant> & links)
    : TaskInput_OnModification()
    {
        addInputModification(links);
    }

    inline Policy& get_modification_policy() { return m_policy; }

private:
    Policy m_policy;
};

class TaskInput_OnTaskValidation : public virtual TaskPolicy {
public:

    class Policy : public virtual BaseTaskInput {
    public:

        Policy(Trampoline<core::TaskEvent_TaskValidation> func)
        : m_trampoline_function(func)
        {}

        void install() override {
            TaskEvent_TaskValidation ev(getTask());
            m_trampoline_function.fct(m_trampoline_function.call,&ev);
        }

        void uninstall() override {}

        std::string toString() const override { return "TaskInput_OnTaskValidation"; }

        const char * getName() const override { return "task_validation"; }

        const std::type_info& getTypeInfo() const override { return typeid(TaskInput_OnTaskValidation); }

    private:
        Trampoline<core::TaskEvent_TaskValidation> m_trampoline_function;
    };

    virtual void on_validation(core::TaskEvent_TaskValidation * ) {}

    TaskInput_OnTaskValidation()
    : m_policy(make_trampoline<&TaskInput_OnTaskValidation::on_validation>(this))
    {
        registerInput(&m_policy);
    }

    inline Policy& get_task_validation_policy() { return m_policy; }

private:
    Policy m_policy;

};

class TaskInput_OnTaskInvalidation : public virtual TaskPolicy {
public:

    class Policy : public virtual BaseTaskInput {
    public:

        Policy(Trampoline<core::TaskEvent_TaskInvalidation> func)
        : m_trampoline_function(func)
        {}

        void install() override {}

        void uninstall() override {
            TaskEvent_TaskInvalidation ev(getTask());
            m_trampoline_function.fct(m_trampoline_function.call,&ev);
        }

        std::string toString() const override { return "NO IMPLEMENTED"; }

        const char * getName() const override { return "task_invalidation"; }

        inline std::string getName() { return std::string(getTask()->getName()) + "::task_invalidation"; }

        const std::type_info& getTypeInfo() const override { return typeid(TaskInput_OnTaskInvalidation); }

    private:
        Trampoline<core::TaskEvent_TaskInvalidation> m_trampoline_function;
    };

    virtual void on_invalidation(core::TaskEvent_TaskInvalidation * ) = 0;

    TaskInput_OnTaskInvalidation()
    : m_policy(make_trampoline<&TaskInput_OnTaskInvalidation::on_invalidation>(this))
    {
        registerInput(&m_policy);
    }

    inline Policy& get_task_invalidation_policy() { return m_policy; }

private:
    Policy m_policy;
};

template<class T>
class TaskInput_OnInternalSignal : public virtual TaskPolicy {
public:

    class Policy : public BaseTaskInput {
    public:
        Policy(const Trampoline<T> & func)
        : m_trampoline_function(func)
        {}

        template<typename ...LinkVariantList>
        Policy(const Trampoline<T> & func,LinkVariantList const&... links)
        : m_trampoline_function(func)
        {
            addInternalInput({links...});
        }

        void install() override {
            for(Signal<T>* signal : m_signals) {
                signal->add_input_on_event(this,m_trampoline_function);
            }
        }

        void uninstall() override {
            for(Signal<T>* signal : m_signals) {
                signal->del_input_on_event(m_trampoline_function);
            }
        }

        inline void addInternalInput(const std::list<Signal<T>*> & internal_signals) {
            for (auto it=internal_signals.cbegin();it!=internal_signals.cend();it++) {
                m_signals.insert(*it);
            }
        }

        std::string toString() const override {
            std::ostringstream oss;
            for (auto* sig : m_signals) {
                oss << " " << sig << " INPUT=" << sig->getInstalledInputs().size() << " REQUIREMENT=" << sig->getInstalledRequirements().size() << std::endl;
            }
            return oss.str();
        }

        const char * getName() const override {
            static const std::string name = core::helper::NameDecoder::decodeFullName(typeid(TaskInput_OnInternalSignal<T>));
            return name.c_str();
        }

        const std::type_info& getTypeInfo() const override { return typeid(TaskInput_OnInternalSignal<T>); }

    private:
        std::set<Signal<T>*> m_signals;

        Trampoline<T> m_trampoline_function;
    };

    TaskInput_OnInternalSignal()
    : m_policy(make_trampoline<&TaskInput_OnInternalSignal::on_internal_signal>(this))
    {
        registerInput(&m_policy);
    }

    template<typename ...Args_t>
    TaskInput_OnInternalSignal(Args_t... args)
    : TaskInput_OnInternalSignal() {
        addInternalInput({args...});
    }

    inline void addInternalInput(std::initializer_list<Signal<T>*> internal_signals) {
        m_policy.addInternalInput(internal_signals);
    }

    virtual void on_internal_signal(T * ev) = 0;

    template<typename T_,
        std::enable_if_t<std::is_same_v<T, T_>, bool> = true>
    inline Policy& get_internal_signal_policy() { return m_policy; }

private:

    Policy m_policy;
};

/// Parent class for TaskInputs which expose a connectable pin
class TaskInput_BaseConnectable : public virtual BaseTaskInput, public virtual BaseConnectable {
public:
    TaskInput_BaseConnectable(BaseLocalTask* owner) :
        m_owner(owner), m_internalData(this) {}

    virtual bool canConnect(BaseSignalOut * sig) = 0;
    virtual bool canConnect(BaseDataSignal * node) = 0;
    
    void connect(BaseSignalOut * sig) {
        if(isConnected(sig)) return;

        m_linked_signals.push_back(sig);
        do_connect(sig);
    }
    void connect(BaseDataSignal * node) {
        if(isConnected(node)) return;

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

    virtual const char* getName() const override = 0;

    const std::string getOwnerPath() const override { return m_owner->getPath(); }

    const std::type_info& getTypeInfo() const override = 0;

    InternalDataContainer& internalData() override { return m_internalData; }

    Allocator* allocator() override { return &m_deallocator; }

protected:
    virtual void do_connect(BaseSignalOut *) = 0;
    virtual void do_connect(BaseDataSignal *) = 0;

    virtual void do_disconnect(BaseSignalOut *) = 0;
    virtual void do_disconnect(BaseDataSignal *) = 0;

    std::vector<BaseSignalOut*> m_linked_signals;
    std::vector<BaseDataSignal*> m_linked_datas;

    BaseLocalTask* m_owner;

    InternalDataContainer m_internalData;
    Allocator m_deallocator;
};

template<class T>
class TaskInput_OnSignal : public virtual TaskPolicy {
public:

    class Policy : public core::TaskInput_BaseConnectable {
    public:

        Policy(BaseLocalTask* owner, const char * name, const char * desc,const Trampoline<T> & func)
        : TaskInput_BaseConnectable(owner)
        , m_signal_name(name)
        , m_description(desc)
        , m_trampoline_function(func)
        {}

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
                sig->add_input_on_event(this,m_trampoline_function);
            }
        }
        void do_connect(BaseDataSignal * node) override {
            for(BaseSignal* signal : node->getSignals()) {
                Signal<T>* sig = dynamic_cast<Signal<T>*>(signal);
                if(!sig) return;

                if(getTask()->isValid()) {
                    sig->add_input_on_event(this,m_trampoline_function);
                }
            }
            
            node->allocator()->add_delete_callback(this,[this, node]{
                node->allocator()->del_delete_callback(this);

                for(BaseSignal* sig : node->getSignals()) {
                    Signal<T>* sigt = dynamic_cast<Signal<T>*>(sig);
                    if(!sigt) continue;

                    sigt->del_input_on_event(m_trampoline_function);
                }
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
                sig->add_input_on_event(this,m_trampoline_function);
            }
        }

        void uninstall() override {
            for(BaseSignalOut* signal : get_linked_signals()) {
                auto sig = dynamic_cast<Signal<T>*>(signal->getSignal());
                sig->del_input_on_event(m_trampoline_function);
            }
        }

        std::string toString() const override { return std::string("Input signal executing on ") + core::helper::NameDecoder::decodeFullClassName(typeid(T)); }

        const char * getName() const override { return m_signal_name; }

        const char * getHelp() const override { return m_description; }

        const std::type_info& getTypeInfo() const override { return typeid(TaskInput_OnSignal<T>); }

    private:
        const char * m_signal_name;
        const char * m_description;
        Trampoline<T> m_trampoline_function;
    };

    TaskInput_OnSignal(BaseLocalTask* owner, const char * name, const char * desc)
    : m_policy(owner,name,desc,make_trampoline<&TaskInput_OnSignal::on_signal>(this))
    {
        registerInput(&m_policy);
    }

    virtual void on_signal(T * ev) = 0;

    inline Policy& get_signal_policy() { return m_policy; }

private:
    Policy m_policy;
};

class TaskInput_OnAnySignal : public virtual TaskPolicy {
public:

    class Policy : public core::TaskInput_BaseConnectable {
    public:

        Policy(BaseLocalTask* owner, const char * name, const char * desc,const TrampolineAny & func)
        : core::TaskInput_BaseConnectable(owner)
        , m_any_signal_name(name)
        , m_any_signal_desc(desc)
        , m_trampoline_function(func)
        {}

        bool canConnect(BaseSignalOut *)  override {
            return true;
        }

        bool canConnect(BaseDataSignal *) override {
            return true;
        }

        void do_connect(BaseSignalOut * signal) override {
            BaseSignal* sig = signal->getSignal();

            signal->allocator()->add_delete_callback(this,[this, signal, sig]{
                sig->del_input_on_any_event(m_trampoline_function);
                signal->allocator()->del_delete_callback(this);
            });

            if(getTask()->isValid())
                sig->add_input_on_any_event(this,m_trampoline_function);
        }

        void do_connect(BaseDataSignal * node) override {
            for(BaseSignal* sig : node->getSignals()) {
                if(getTask()->isValid())
                    sig->add_input_on_any_event(this,m_trampoline_function);
            }

            node->allocator()->add_delete_callback(this,[this, node]{
                node->allocator()->del_delete_callback(this);

                for(BaseSignal* sig : node->getSignals())
                    sig->del_input_on_any_event(m_trampoline_function);
            });
        }

        void do_disconnect(BaseSignalOut * signal) override {
            BaseSignal* sig = signal->getSignal();
            signal->allocator()->del_delete_callback(this);
            sig->del_input_on_any_event(m_trampoline_function);
        }
        void do_disconnect(BaseDataSignal * node) override {
            for(BaseSignal* sig : node->getSignals()) {
                node->allocator()->del_delete_callback(this);
                sig->del_input_on_any_event(m_trampoline_function);
            }
        }

        void install() override {
            for(BaseSignalOut* signal : get_linked_signals()) {
                BaseSignal* sig = signal->getSignal();
                sig->add_input_on_any_event(this,m_trampoline_function);
            }
        }

        void uninstall() override {
            for(BaseSignalOut* signal : get_linked_signals()) {
                BaseSignal* sig = signal->getSignal();
                sig->del_input_on_any_event(m_trampoline_function);
            }
        }

        std::string toString() const override { return std::string("Input signal executing on OnAnySignal"); }

        const char * getName() const override { return m_any_signal_name; }

        const char * getHelp() const override { return m_any_signal_desc; }

        const std::type_info& getTypeInfo() const override { return typeid(TaskInput_OnAnySignal); }

    private:
        const char * m_any_signal_name;
        const char * m_any_signal_desc;

        TrampolineAny m_trampoline_function;
    };

    TaskInput_OnAnySignal(BaseLocalTask* owner, const char * name,const char * desc)
    : m_policy(owner,name,desc,make_trampoline<&TaskInput_OnAnySignal::on_any_event>(this))
    {
        registerInput(&m_policy);
    }

    virtual void on_any_signal() = 0;

    inline Policy& get_any_signal_policy() { return m_policy; }

private:
    Policy m_policy;

    void on_any_event(void * ) { on_any_signal(); }
};

}
