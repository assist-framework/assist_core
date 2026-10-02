#pragma once

#include <assist/core/helper/Cast.h>
#include <set>
#include <string>
#include <cmath>
#include <functional>
#include <list>
#include <variant>
#include <unordered_set>

#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/Base.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {

class TaskInput_OnModification : public virtual TaskPolicy {
public:

    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataSignal*, BaseParams *>;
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

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }

        ~Policy() override {
            destroySentinelle();

            auto in = m_inputs_data_link_in;
            for (auto& link : in) delInput(link);

            auto inout = m_inputs_data;
            for (auto& link : inout) delInput(link);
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
                link->add_delete_callback(this,[this,link](){ delInput(link); });
            }
        }

        void addInput(BaseDataSignal * link) {
            if (getTask() == NULL) {
                m_to_install.push_back(link);
            } else {
                m_inputs_data.insert(link);
                link->add_delete_callback(this,[this,link](){ delInput(link); });
            }
        }

        void addInput(BaseParams * p) {
            if (auto c = p->toConnectable()) {
                addInput(c);
            }
        }

        void delInput(BaseDataLinkIn * link) {
            link->del_delete_callback(this);
            m_inputs_data_link_in.erase(link);
            link->signal_connection.del_input_on_event(m_trampoline_connection);
            link->signal_disconnection.del_input_on_event(m_trampoline_disconnection);
            uninstall_input(link,link->getLinked());
        }

        void delInput(BaseDataSignal * link) {
            link->del_delete_callback(this);
            m_inputs_data.erase(link);
            uninstall_input(link);
        }

        void delInput(BaseParams * p) {
            if (auto c = p->toConnectable()) {
                delInput(c);
            }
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
            for(auto & link : m_inputs_data) {
               install_input(link);
            }
        }

        void uninstall() override {
            //Warning ! uninstall is called after requirement ==> this means that the input link is not anymore connected
            //The following loop will not uninstall the signal since link->getLinked() = NULL (It's juste here for consistency)
            //That means that the input is still listening for connections. Therefore we will be notifyed opf disconnections and we can get the disonnected pin from the event
            for(auto link : m_inputs_data_link_in) {
                 uninstall_input(link,link->getLinked());
            }
            for(auto & link : m_inputs_data) {
                uninstall_input(link);
            }
        }

        std::string toString() const override {
            std::string res = core::helper::NameDecoder::decodeFullName(typeid(*this)) + " : [";
            for (const auto& link : m_inputs_data_link_in) res += std::string(link->getName()) + " ";
            for (const auto& link : m_inputs_data) res += std::string(link->getName()) + " ";
            res += "]";
            return res;
        }

        const char * getName() const override { return "modification"; }

    protected:
        std::list<LinkVariant> m_to_install;
        std::set<BaseDataLinkIn*> m_inputs_data_link_in;
        std::set<BaseDataSignal*> m_inputs_data;

        Trampoline<core::TaskEvent_Modification> m_trampoline_modification;
        Trampoline<core::TaskEvent_Connection> m_trampoline_connection;
        Trampoline<core::TaskEvent_Disconnection> m_trampoline_disconnection;

        inline void install_input(BaseDataLinkIn * /*link*/,BaseConnectable * linked) {
            if (linked==NULL) return;
            for (auto s : linked->getSignals()) {
                if (auto sig = dynamic_cast<InternalSignal<TaskEvent_Modification>*>(s)) {
                    if (! sig->hasTrampolineInput(m_trampoline_modification))
                        sig->add_input_on_event(this, m_trampoline_modification);
                }
            }
        }

        inline void uninstall_input(BaseDataLinkIn * link, BaseConnectable * linked) {
            if (linked==NULL) return;

            for (auto s : linked->getSignals()) {
                if (auto sig = dynamic_cast<InternalSignal<TaskEvent_Modification>*>(s)) {
                    sig->del_input_on_event(m_trampoline_modification);
                }
            }

            link->signal_connection.del_input_on_event(m_trampoline_connection);
            link->signal_disconnection.del_input_on_event(m_trampoline_disconnection);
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

    inline void addInput(BaseDataSignal * link) { m_policy.addInput(link); }

    inline void delInput(BaseDataLinkIn * link) { m_policy.delInput(link); }

    inline void delInput(BaseDataSignal * link) { m_policy.delInput(link); }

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

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }

        ~Policy() override {
            destroySentinelle();
        }

        void install() override {
            TaskEvent_TaskValidation ev(getTask());
            m_trampoline_function.fct(m_trampoline_function.call,&ev);
        }

        void uninstall() override {}

        std::string toString() const override { return "TaskInput_OnTaskValidation"; }

        const char * getName() const override { return "task_validation"; }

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

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }
        ~Policy() override {
            destroySentinelle();
        }

        void install() override {}

        void uninstall() override {
            TaskEvent_TaskInvalidation ev(getTask());
            m_trampoline_function.fct(m_trampoline_function.call,&ev);
        }

        std::string toString() const override { return "TaskInput_OnTaskInvalidation"; }

        const char * getName() const override { return "task_invalidation"; }

        inline std::string getName() { return std::string(getTask()->getName()) + "::task_invalidation"; }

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

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }
        ~Policy() override {
            const auto signals = m_signals;
            delInternalInput(std::list<InternalSignal<T>*>(signals.begin(), signals.end()));
            destroySentinelle();
        }

        void install() override {
            for(InternalSignal<T>* signal : m_signals) {
                signal->add_input_on_event(this,m_trampoline_function);
            }
        }

        void uninstall() override {
            for(InternalSignal<T>* signal : m_signals) {
                signal->del_input_on_event(m_trampoline_function);
            }
        }

        inline void addInternalInput(const std::list<InternalSignal<T>*> & internal_signals) {
            for (auto * signal : internal_signals) {
                if (!signal || m_signals.contains(signal))
                    continue;
                m_signals.insert(signal);
                signal->add_delete_callback(this, [this, signal]() { delInternalInput({signal}); });
                signal->onInputConnected();
                if (getTask() && getTask()->isTaskValid())
                    signal->add_input_on_event(this, m_trampoline_function);
            }
        }

        inline void delInternalInput(const std::list<InternalSignal<T>*> & internal_signals) {
            for (auto * signal : internal_signals) {
                if (!signal || !m_signals.contains(signal))
                    continue;
                signal->del_delete_callback(this);
                signal->del_input_on_event(m_trampoline_function);
                m_signals.erase(signal);
            }
        }

        std::string toString() const override {
            std::ostringstream oss;

            oss << typeid(*this) << " : " ;
            for (auto* sig : m_signals) {
                unsigned sz_in = 0;
                unsigned sz_req = 0;
                unsigned sz_cb = 0;
                for (auto it = sig->getInstalledInputs().begin();it!=sig->getInstalledInputs().end();++it) sz_in++;
                for (auto it = sig->getInstalledRequirements().begin();it!=sig->getInstalledRequirements().end();++it) sz_req++;
                for (auto it = sig->getInstalledCallbacks().begin();it!=sig->getInstalledCallbacks().end();++it) sz_cb++;

                oss << " " << sig << " INPUT=" << sz_in << " REQUIREMENT=" << sz_req << " CALLBACKS=" << sz_cb << std::endl;
            }
            return oss.str();
        }

        const char * getName() const override {
            static const std::string name = core::helper::NameDecoder::decodeFullName(typeid(TaskInput_OnInternalSignal<T>));
            return name.c_str();
        }

    private:
        std::set<InternalSignal<T>*> m_signals;

        Trampoline<T> m_trampoline_function;
    };

    TaskInput_OnInternalSignal()
    : m_policy(make_trampoline<&TaskInput_OnInternalSignal::on_internal_signal>(this))
    {
        registerInput(&m_policy);
    }

    /**
     * @brief Construct a new TaskInput_OnInternalSignal object
     * 
     * @param signal The first signal to trigger upon, guarentees that at least one signal is given.
     * @param signals Other optional signals, if this task should trigger on multiple signals.
     */
    template<typename ...Signals_t>
    TaskInput_OnInternalSignal(Signals_t *... signals)
        : TaskInput_OnInternalSignal()
    {
        addInternalInput(signals...);
    }

    template<typename ...Signals_t>
    inline void addInternalInput(Signals_t *... signals) {
        static_assert((std::is_same_v<Signals_t, InternalSignal<T>> && ...));
        m_policy.addInternalInput({signals...});
    }

    inline void addInternalInput(std::initializer_list<InternalSignal<T>*> internal_signals) {
        m_policy.addInternalInput(internal_signals);
    }

    template<typename ...Signals_t>
    inline void delInternalInput(Signals_t *... signals) {
        static_assert((std::is_same_v<Signals_t, InternalSignal<T>> && ...));
        m_policy.delInternalInput({signals...});
    }

    inline void delInternalInput(std::initializer_list<InternalSignal<T>*> internal_signals) {
        m_policy.delInternalInput(internal_signals);
    }

    virtual void on_internal_signal(T * ev) = 0;

    template<typename T_,
        std::enable_if_t<std::is_same_v<T, T_>, bool> = true>
    inline Policy& get_internal_signal_policy() { return m_policy; }

private:

    Policy m_policy;
};


//Template dispatcher
class BaseTaskInput_OnSignal : public virtual TaskPolicy {
public:
    virtual ~BaseTaskInput_OnSignal() {}

    template<typename T>
    inline typename TaskInput_OnSignal<T>::Policy& onSignal();
};


/// Parent class for TaskInputs which expose a connectable pin
class TaskInput_BaseConnectable : public virtual BaseTaskInput, public virtual BaseConnectable {
public:

    const char* getName() const override = 0;

    virtual const std::type_info& getSignalTypeInfo() const = 0;

    bool isConnected(const BaseInternalSignal *s) const {
        return m_connected.count((BaseInternalSignal *)s);
    }

    Iterable<BaseConnectable> connectedTo() const override {
        std::unordered_set<BaseConnectable*> res;
        for (auto s : m_connected) {
            if (auto c = dynamic_cast<BaseConnectable*>(s->getOwner())) res.insert(c);
        }
        return core::makeContainerIterable<BaseConnectable>(std::move(res));
    }

    Iterable<BaseInternalSignal> connectedSignals() const { return core::makeContainerIterable<BaseInternalSignal>(m_connected); }

    virtual bool canConnect(const BaseInternalSignal *, std::stringstream* err = nullptr) = 0;

    virtual void connect(BaseInternalSignal *) = 0;

    virtual void disconnect(BaseInternalSignal *) = 0;

    bool isInputConnectable() const override { return true; }

    bool isOutputConnectable() const override { return false; }

    const std::unordered_set<BaseInternalSignal*> & getConnectectedSignals() const { return m_connected; }

protected:
    std::unordered_set<BaseInternalSignal*> m_connected;
};

template<class T>
class TaskInput_OnSignal : public virtual BaseTaskInput_OnSignal {
public:

    class Policy : public core::TaskInput_BaseConnectable {
    public:

        Policy(const char * name, const char * desc,const Trampoline<T> & func)
        : m_signal_name(name)
        , m_description(desc)
        , m_trampoline_function(func)
        {}

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }
        ~Policy() override {
            auto connected = m_connected;
            for (auto s : connected) disconnect(s);
            destroySentinelle();
        }

        bool canConnect(const BaseInternalSignal* sig, std::stringstream* err = nullptr) override {
            if (sig == nullptr) {
                if (err) *err << "Connection failed: source signal pointer is null.";
                return false;
            }

            if (!dynamic_cast<const InternalSignal<T>*>(sig)) {
                if (err) {
                    *err << "Connection failed: incompatible signal type.\n"
                         << "Source type: " << getSignalTypeInfo() << "\n"
                         << "Dest type: " << sig->getSignalTypeInfo();
                }
                return false;
            }

            return true;
        }

        void connect(BaseInternalSignal * signal) override {
            if (isConnected(signal)) return;
            if (! canConnect(signal)) return;

            InternalSignal<T>* sig = dynamic_cast<InternalSignal<T>*>(signal);
            if (sig == NULL) return;

            m_connected.insert(sig);

            signal->add_delete_callback(this,[this, signal]{ disconnect(signal); });
            signal->onInputConnected();
            if(getTask() && getTask()->isTaskValid()) {
                sig->add_input_on_event(this,m_trampoline_function);
            }
        }

        void disconnect(BaseInternalSignal * signal) override {
            InternalSignal<T>* sig = dynamic_cast<InternalSignal<T>*>(signal);
            if(!sig) return;
            
            signal->del_delete_callback(this);
            m_connected.erase(sig);
            sig->del_input_on_event(m_trampoline_function);
        }

        void install() override {
            for(auto signal : m_connected) {
                dynamic_cast<InternalSignal<T>*>(signal)->add_input_on_event(this,m_trampoline_function);
            }
        }

        void uninstall() override {
            for(auto signal : m_connected) {
                dynamic_cast<InternalSignal<T>*>(signal)->del_input_on_event(m_trampoline_function);
            }
        }

        std::string toString() const override {
            return core::helper::NameDecoder::decodeFullName(typeid(*this));
        }

        const char * getName() const override { return m_signal_name; }

        const char * getHelp() const override { return m_description; }

        const std::type_info& getSignalTypeInfo() const override { return typeid(T); }

        BaseConnectableOwner * getConnectableOwner() const override { return getTask(); }

    private:
        const char * m_signal_name;
        const char * m_description;
        Trampoline<T> m_trampoline_function;
    };

    TaskInput_OnSignal(const char * name, const char * desc)
    : signal_onSignal(name,desc,make_trampoline<&TaskInput_OnSignal::on_signal>(this))
    {
        registerInput(&signal_onSignal);
    }

    virtual void on_signal(T * ev) = 0;

    Policy signal_onSignal;

};

class TaskInput_OnAnySignal : public virtual TaskPolicy {
public:

    class Policy : public core::TaskInput_BaseConnectable {
    public:

        Policy(const char * name, const char * desc,const TrampolineAny & func)
        : m_any_signal_name(name)
        , m_any_signal_desc(desc)
        , m_trampoline_function(func)
        {}

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }
        ~Policy() override {
            auto connected = m_connected;
            for (auto s : connected) disconnect(s);
            destroySentinelle();
        }

        bool canConnect(const BaseInternalSignal * /*signal*/, std::stringstream* /*err*/ = nullptr)  override {
            return true;
        }

        void connect(BaseInternalSignal * signal) override {
            if (isConnected(signal)) return;
            if (! canConnect(signal)) return;

            m_connected.insert(signal);

            signal->add_delete_callback(this,[this, signal]{ disconnect(signal); });
            signal->onInputConnected();

            if(getTask() && getTask()->isTaskValid())
                signal->add_input_on_any_event(this,m_trampoline_function);
        }

        void disconnect(BaseInternalSignal * signal) override {
            signal->del_delete_callback(this);
            signal->del_input_on_any_event(m_trampoline_function);
            m_connected.erase(signal);
        }

        void install() override {
            for(BaseInternalSignal* signal : m_connected) {
                signal->add_input_on_any_event(this,m_trampoline_function);
            }
        }

        void uninstall() override {
            for(BaseInternalSignal* signal : m_connected) {
                signal->del_input_on_any_event(m_trampoline_function);
            }
        }

        BaseConnectableOwner * getConnectableOwner() const override { return getTask(); }

        std::string toString() const override { return "TaskInput_OnAnySignal"; }

        const char * getName() const override { return m_any_signal_name; }

        const char * getHelp() const override { return m_any_signal_desc; }

        const std::type_info& getSignalTypeInfo() const override { return typeid(*this); }


    private:
        const char * m_any_signal_name;
        const char * m_any_signal_desc;
        TrampolineAny m_trampoline_function;
    };

    TaskInput_OnAnySignal(const char * name,const char * desc)
    : signal_onAnySignal(name,desc,make_trampoline<&TaskInput_OnAnySignal::on_any_event>(this))
    {
        registerInput(&signal_onAnySignal);
    }

    virtual void on_any_signal() = 0;

    inline Policy * get_any_signal() { return &signal_onAnySignal; }

    Policy signal_onAnySignal;

private:
    void on_any_event(void * ) { on_any_signal(); }
};


template<typename T>
inline typename TaskInput_OnSignal<T>::Policy& BaseTaskInput_OnSignal::onSignal() {
    return dynamic_cast<TaskInput_OnSignal<T>*>(this)->signal_onSignal;
}

}
