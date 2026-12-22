#pragma once

#include <cmath>
#include <assist/core/helper/Cast.h>
#include <assist/core/model/Allocator.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <vector>
#include <memory>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/factory/TreeFactory.h>

namespace assist::core {


class InternalDataOwner : public virtual Base {
public:

    inline InternalDataContainer & internalData() { return m_internal_data; }

protected:
    InternalDataContainer m_internal_data;
};

class BaseTaskInput : public virtual Allocator {
    friend class BaseTaskPolicy;
    friend class LocalTask;

public:

    BaseTaskInput()
    : m_task(NULL) {}

    virtual std::string toString() const = 0;

    virtual void install() = 0;

    virtual void uninstall() = 0;

    inline BaseLocalTask * getTask() const { return m_task; }

    virtual const char * getName() const = 0;

    virtual void finalize(BaseLocalTask * t) { m_task = t; }

protected:
    BaseLocalTask * m_task;
};

class BaseTaskRequirement : public virtual Allocator {
    friend class BaseTaskPolicy;
    friend class LocalTask;
public:

    BaseTaskRequirement()
    : m_task(NULL) {}

    virtual std::string toString() const = 0;

    virtual bool canExecute() = 0;

    inline BaseLocalTask * getTask() { return m_task; }

    virtual void install() = 0;

    virtual void finalize(BaseLocalTask * t) {
        m_task = t;
        install();
    }

protected:
    BaseLocalTask * m_task;
};

template<typename T>
struct member_traits;

template<class T, class EV, auto Method>
static void fct_wrapper(void* obj, EV* ev) {
    T* object = static_cast<T*>(obj);
    (object->*Method)(ev);
}

// spécialisation pour méthode membre
template<typename C, typename R, typename Arg>
struct member_traits<R(C::*)(Arg*)> {
    using class_type = C;
    using arg_type = Arg;
};

template<typename R, typename EV>
struct member_traits<R (*)(void*, EV*)> {
    using class_type = void;
    using arg_type   = EV;
};

template<class EVENT>
struct Trampoline {
    void (*fct)(void*, EVENT*);
    void* call;
};

using TrampolineAny = Trampoline<void>;

template<auto Method>
constexpr auto make_trampoline(void* call) {
    using Traits = member_traits<decltype(Method)>;
    using T = typename Traits::class_type;
    using EV = typename Traits::arg_type;

    return Trampoline<EV>{
        &fct_wrapper<T, EV, Method>,
        call
    };
}

class TaskPolicy {
    friend class BaseTaskRequirement;
    friend class BaseTaskInput;
    friend class TaskNode;
public:

    TaskPolicy()
    : m_valid(false)
    {}

    inline bool isTaskValid() const { return m_valid;}

    Iterable<BaseTaskInput> get_inputs() const {
        return core::makeContainerIterable<BaseTaskInput>(m_inputs);
    }

    const std::vector<BaseTaskRequirement*> & get_requirements() const {
        return m_requirements;
    }

    void updateValidity() {
        if (! isFinalized()) return;
        bool prev_valid = isTaskValid();

        m_valid = is_requirement_met();

        if (!prev_valid && isTaskValid()) install_inputs_on_links();
        else if (prev_valid && !isTaskValid()) uninstall_inputs_on_links();
    }

    bool is_requirement_met() {
        for (unsigned i=0;i<m_requirements.size();i++) {
            if (! m_requirements[i]->canExecute()) {
                return false;
            }
        }
        return true;
    }

    void invalidate() {
        m_valid = false;
        uninstall_inputs_on_links();
    }

    void finalize_policy(BaseLocalTask* task) {
        m_valid = false;

        for (unsigned i=0;i<m_requirements.size();i++) {
            m_requirements[i]->finalize(task);
        }

        for (unsigned i=0;i<m_inputs.size();i++) {
            m_inputs[i]->finalize(task);
        }

        updateValidity();
    }

    virtual void valididtyInfo(std::stringstream * info) const {
        for (auto r : m_requirements) {
            if (! r->canExecute()) {
                *info << typeid(*r) << " is not valid" << std::endl;
            }
        }
    }

    virtual bool isFinalized() const = 0;

protected:
    bool m_valid;
    std::vector<BaseTaskInput *> m_inputs;
    std::vector<BaseTaskRequirement *> m_requirements;

    void install_inputs_on_links() {
        for (unsigned i=0;i<m_inputs.size();i++) {
            m_inputs[i]->install();
        }
    }

    void uninstall_inputs_on_links() {
        for (unsigned i=0;i<m_inputs.size();i++) {
            m_inputs[i]->uninstall();
        }
    }

    void registerInput(BaseTaskInput * in) {
        m_inputs.push_back(in);
    }

    void registerRequirement(BaseTaskRequirement * req) {
        m_requirements.push_back(req);
    }

};

class BaseLocalTask : public virtual Allocator, public virtual InternalDataOwner, public virtual TaskPolicy, public virtual core::BaseConnectableOwner {
    template<class T>
    friend class InternalSignal;

private:
    std::vector<BaseSignalOut*> m_signals_out;

public:

    BaseLocalTask()
    : m_numberOfExecution(0)
    {}

    // Tasks are registered by address and own links to their inputs, signals
    // and internal data. Copying or moving would invalidate those registrations.
    BaseLocalTask(const BaseLocalTask&) = delete;
    BaseLocalTask& operator=(const BaseLocalTask&) = delete;
    BaseLocalTask(BaseLocalTask&&) = delete;
    BaseLocalTask& operator=(BaseLocalTask&&) = delete;

    virtual const char * getHelp() const = 0;

    inline unsigned long getNbExec() const { return m_numberOfExecution; }

    const char * getName() const override = 0;

    virtual unsigned execID() = 0;

    BaseSignalOut* getOutputSignal(const std::string & name);

    Iterable<BaseSignalOut> getOutputSignals() const { return core::makeContainerIterable<BaseSignalOut>(m_signals_out); }

    virtual void registerSignalOut(BaseSignalOut* d);

    virtual void unregisterSignalOut(BaseSignalOut* d);

    virtual BaseConnectableOwner * getConnectableOwner() const = 0;

    bool isFinalized() const override { return getContainerContext() != NULL; }

protected:
    unsigned long m_numberOfExecution;
};

class TaskContainer : public virtual BaseConnectableOwner {
public:

    void register_task(BaseLocalTask *t) {
        m_tasks.push_back(t);
    }

    void unregister_task(BaseLocalTask *t) {
        for (auto it = m_tasks.begin(); it != m_tasks.end(); ) {
            if (*it == t) {
                it = m_tasks.erase(it);
                break;
            } else {
                ++it;
            }
        }
    }

    const std::vector<BaseLocalTask*> & getTasks() const { return m_tasks; }

    inline unsigned execID(BaseLocalTask* t) {
        for (unsigned i=0;i<m_tasks.size();i++) {
            if (m_tasks[i] == t) return i;
        }
        std::cerr << "[Task] The requested task is not registered on this component." << std::endl;
        return m_tasks.size();
    }

private:
    std::vector<BaseLocalTask*> m_tasks;
};


class BaseInterfaceContainer {
public:

    virtual BaseDataInterface * getDataInterface() = 0;

    virtual const BaseDataInterface * getDataInterface() const = 0;

    virtual bool isValid() const = 0;

};

class BaseLinkContainer : public virtual BaseConnectableOwner {
    friend class BaseDataIn;
    friend class BaseDataOut;
    friend class BaseDataLinkIn;
    friend class BaseDataLinkOut;
    friend class BaseDataLinkInOut;
    friend class BaseDataListInput;
    friend class BaseDataListOutput;

protected:
    std::vector<BaseDataIn* > m_data_in;
    std::vector<BaseDataOut* > m_data_out;
    std::vector<BaseDataLinkIn*> m_input_links;
    std::vector<BaseDataLinkOut*> m_output_links;
    std::vector<BaseDataLinkInOut*> m_inout_links;
    std::vector<BaseDataListInput*> m_list_input;
    std::vector<BaseDataListOutput*> m_list_output;

public:

    BaseLinkContainer() = default;
    BaseLinkContainer(const BaseLinkContainer&) = delete;
    BaseLinkContainer& operator=(const BaseLinkContainer&) = delete;

    BaseLinkContainer(BaseLinkContainer&&) = delete;
    BaseLinkContainer& operator=(BaseLinkContainer&&) = delete;


    BaseLink* getLink(const std::string & name);

    BaseDataIn* findDataIn(const std::string & name);

    BaseDataOut* findDataOut(const std::string & name);

    const std::vector<BaseDataIn*> & getDataIn() const { return m_data_in; }

    const std::vector<BaseDataOut*> & getDataOut() const { return m_data_out; }

    const std::vector<BaseDataLinkIn*> & getInputLinks() const { return m_input_links; }

    const std::vector<BaseDataLinkOut*> & getOutputLinks() const { return m_output_links; }

    const std::vector<BaseDataLinkInOut*> & getInOutputLinks() const { return m_inout_links; }

    const std::vector<BaseDataListInput*> & getListInputs() const { return m_list_input; }

    const std::vector<BaseDataListOutput*> & getListOutputs() const { return m_list_output; }

    Iterable<BaseLink> getLinks() const;

    // wrappers
    void registerDataIn(BaseDataIn* d);
    void unregisterDataIn(BaseDataIn* d);

    void registerDataOut(BaseDataOut* d);
    void unregisterDataOut(BaseDataOut* d);

    void registerInputLink(BaseDataLinkIn* d);
    void unregisterInputLink(BaseDataLinkIn* d);

    void registerOutputLink(BaseDataLinkOut* d);
    void unregisterOutputLink(BaseDataLinkOut* d);

    void registerInOutputLink(BaseDataLinkInOut* d);
    void unregisterInOutputLink(BaseDataLinkInOut* d);

    void registerListInput(BaseDataListInput* d);
    void unregisterListInput(BaseDataListInput* d);

    void registerListOutput(BaseDataListOutput* d);
    void unregisterListOutput(BaseDataListOutput* d);

};

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class SignalContainer {
public:

    SignalContainer() = default;
    SignalContainer(const SignalContainer&) = delete;
    SignalContainer& operator=(const SignalContainer&) = delete;

    SignalContainer(SignalContainer&&) = delete;
    SignalContainer& operator=(SignalContainer&&) = delete;

    void addSignal(BaseInternalSignal * s) {
        m_signals.push_back(s);
    }

    virtual Iterable<BaseInternalSignal> getSignals() const {
        return makeContainerIterable<BaseInternalSignal>(m_signals);
    }

protected:
    std::vector<BaseInternalSignal *> m_signals;
};

class BaseInternalSignal : public Allocator {
    friend class BaseTaskIntaller;
public:

    virtual void onInputConnected() {}

    virtual const std::type_info & getSignalTypeInfo() const = 0;

    virtual Iterable<BaseTaskInput> getInstalledInputs() const = 0;

    virtual Iterable<BaseTaskRequirement> getInstalledRequirements() const  = 0;

    virtual Iterable<Allocator> getInstalledCallbacks() const  = 0;

    virtual SignalContainer* getOwner() const = 0;

    template<auto Method>
    inline void del_requirement_function() {
        using Traits = member_traits<decltype(Method)>;
        using T  = typename Traits::class_type;
        using EV = typename Traits::arg_type;
        del_requirement_by_function((void*) &fct_wrapper<T, EV, Method>);
    }

    template<auto Method>
    inline void del_input_function() {
        using Traits = member_traits<decltype(Method)>;
        using T  = typename Traits::class_type;
        using EV = typename Traits::arg_type;
        del_input_by_function((void*) &fct_wrapper<T, EV, Method>);
    }

    template<auto Method>
    inline void del_callback_function() {
        using Traits = member_traits<decltype(Method)>;
        using T  = typename Traits::class_type;
        using EV = typename Traits::arg_type;
        del_callback_by_function((void*) &fct_wrapper<T, EV, Method>);
    }

protected:
    friend class TaskInput_OnAnySignal;

    virtual void add_input_on_any_event(BaseTaskInput* key,const TrampolineAny & f) = 0;

    virtual void add_requirement_on_any_event(BaseTaskRequirement* key,const TrampolineAny & f) = 0;

    inline void del_requirement_on_any_event(const TrampolineAny & f) { del_requirement_by_function((void*) f.fct); }

    inline void del_input_on_any_event(const TrampolineAny & f) { del_input_by_function((void*) f.fct); }

    virtual void del_requirement_by_function(void *fct) = 0;

    virtual void del_input_by_function(void *fct) = 0;

    virtual void del_callback_by_function(void *fct) = 0;

};

template<class EV>
class InternalSignal : public BaseInternalSignal {
public:

    using SignalTrampoline = Trampoline<EV>;

    struct TaskInputEntry {
        SignalTrampoline trampoline;
        BaseTaskInput* input;
        const char * name;
        mutable unsigned long * n_execution;
        mutable bool executing;

        bool operator<(TaskInputEntry const& other) const {
            return input->getTask()->execID() < other.input->getTask()->execID();
        }
    };

    struct TaskRequirementEntry {
        SignalTrampoline trampoline;
        BaseTaskRequirement * requirement;
    };

    struct TaskCallbackEntry {
        SignalTrampoline trampoline;
        Allocator * allocator;
    };

    InternalSignal(SignalContainer* owner)
    : m_owner(owner) {
        owner->addSignal(this);
    }

    InternalSignal(const InternalSignal&) = delete;
    InternalSignal& operator=(const InternalSignal&) = delete;

    InternalSignal(InternalSignal&&) = delete;
    InternalSignal& operator=(InternalSignal&&) = delete;


    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~InternalSignal() override { InternalSignal::destroySentinelle(); }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        EV ev(args...);
        notify(&ev);
    }

    inline void notify(EV* ev) const {
        // REQUIREMENTS (safe, tasks are not removed here)
        for(size_t i = 0; i < m_tasks_requirements.size(); i++) {
            auto& e = m_tasks_requirements[i];
            e.trampoline.fct(e.trampoline.call,ev);
        }

        // INPUTS (these can remove themselves → need iterator-safe loop)
        for(size_t i = 0; i < m_tasks_inputs.size();) {
            auto& e = m_tasks_inputs[i];
            if (e.executing) {
                std::cerr << "[Task] Recursive execution detected in '" << e.name
                          << "' on thread " << std::this_thread::get_id() << "; execution was stopped." << std::endl;
                ++i;
                continue;
            }

            auto r = helper::AdvancedTimer::isActivatedTimer()
                ? helper::AdvancedTimer::stepBegin(e.name, e.input->getTask())
                : helper::AdvancedTimer::RecordRef{};
            (*e.n_execution)++;
            e.executing = true;
            const auto trampoline = e.trampoline;
            trampoline.fct(trampoline.call,ev);
            helper::AdvancedTimer::stepEnd(r);

            if (i < m_tasks_inputs.size() &&
                m_tasks_inputs[i].trampoline.call == trampoline.call &&
                m_tasks_inputs[i].trampoline.fct == trampoline.fct) {
                m_tasks_inputs[i].executing = false;
                ++i;
                continue;
            }

            auto next = std::find_if(m_tasks_inputs.begin(), m_tasks_inputs.end(),
                [&](const TaskInputEntry& entry) {
                    return entry.trampoline.call == trampoline.call &&
                           entry.trampoline.fct == trampoline.fct;
                });
            if (next != m_tasks_inputs.end()) {
                next->executing = false;
                i = static_cast<size_t>(next - m_tasks_inputs.begin()) + 1;
            }
        }

        // Last step : callback
        for(size_t i = 0; i < m_tasks_callback.size(); i++) {
            auto& e = m_tasks_callback[i];
            e.trampoline.fct(e.trampoline.call,ev);
        }
    }

    const std::type_info& getSignalTypeInfo() const override { return typeid(EV); }

    Iterable<BaseTaskInput> getInstalledInputs() const override {
        return makeTransformIterable<BaseTaskInput>(m_tasks_inputs,[](const TaskInputEntry & e){ return e.input; });
    }

    Iterable<BaseTaskRequirement> getInstalledRequirements() const override {
        return makeTransformIterable<BaseTaskRequirement>(m_tasks_requirements,[](const TaskRequirementEntry & e){ return e.requirement; });
    }

    Iterable<Allocator> getInstalledCallbacks() const override {
        return makeTransformIterable<Allocator>(m_tasks_callback,[](const TaskCallbackEntry & e){ return e.allocator; });
    }

    // ---- INPUTS ----

    inline bool hasTrampolineRequirement(const SignalTrampoline & f) {
        for (unsigned i=0;i<m_tasks_requirements.size();i++)
            if (m_tasks_requirements[i].trampoline.call == f.call &&
                m_tasks_requirements[i].trampoline.fct == f.fct)
                return true;
        return false;
    }

    inline bool hasTrampolineInput(const SignalTrampoline & f) {
        for (unsigned i=0;i<m_tasks_inputs.size();i++)
            if (m_tasks_inputs[i].trampoline.call == f.call &&
                m_tasks_inputs[i].trampoline.fct == f.fct)
                return true;
        return false;
    }

    void add_requirement_on_event(BaseTaskRequirement * req,const SignalTrampoline & f) {
        TaskRequirementEntry e{f,req};
        m_tasks_requirements.push_back(e);
    }

    void add_input_on_event(BaseTaskInput* task, const SignalTrampoline & f) {
        if (hasTrampolineInput(f)) return;
        TaskInputEntry e{f,
                         task,
                         task->getTask()->getName(),
                         &task->getTask()->m_numberOfExecution,
                         false};

        if (task->getTask()) {
            auto it = std::lower_bound(m_tasks_inputs.begin(), m_tasks_inputs.end(), e);
            m_tasks_inputs.insert(it, e);
        } else {
            m_tasks_inputs.push_back(e);
        }
    }

    void add_callback_on_event(Allocator * a, const SignalTrampoline & f) {
        TaskCallbackEntry e{f,a};
        m_tasks_callback.push_back(e);
    }

    inline void del_input_on_event(const SignalTrampoline & f) {
        m_tasks_inputs.erase(
            std::remove_if(m_tasks_inputs.begin(), m_tasks_inputs.end(),
                [&](const TaskInputEntry& e) {
                    return e.trampoline.call == f.call && e.trampoline.fct == f.fct;
                }), m_tasks_inputs.end());
    }

    inline void del_requirement_on_event(const SignalTrampoline & f) {
        del_requirement_by_function((void*)f.fct);
    }

    // Unlike the legacy function-only removal, this matches the listener
    // identity as well. Several DataViews may subscribe to one source.
    void remove_callback_on_event(const SignalTrampoline & f) {
        m_tasks_callback.erase(
            std::remove_if(m_tasks_callback.begin(), m_tasks_callback.end(),
                [&](const TaskCallbackEntry& e) {
                    return e.trampoline.call == f.call &&
                           e.trampoline.fct == f.fct;
                }), m_tasks_callback.end());
    }

    inline void del_callback_on_event(const SignalTrampoline & f) {
        del_callback_by_function((void*)f.fct);
    }

    void del_requirement_by_function(void * f) override {
        m_tasks_requirements.erase(
            std::remove_if(m_tasks_requirements.begin(), m_tasks_requirements.end(),
                [f](auto const& e){ return f == (void*) e.trampoline.fct;}),m_tasks_requirements.end());
    }

    void del_callback_by_function(void * f) override {
        m_tasks_callback.erase(
            std::remove_if(m_tasks_callback.begin(), m_tasks_callback.end(),
                           [f](auto const& e){ return f == (void*) e.trampoline.fct;}),m_tasks_callback.end());        
    }

    void del_input_by_function(void * f) override {
        m_tasks_inputs.erase(
            std::remove_if(m_tasks_inputs.begin(), m_tasks_inputs.end(),
                           [f](auto const& e){ return f == (void*) e.trampoline.fct; }),m_tasks_inputs.end());
    }

    SignalContainer* getOwner() const override {
        return m_owner;
    }

private:
    friend class TaskInput_OnAnySignal;
    std::vector<TaskRequirementEntry> m_tasks_requirements;
    std::vector<TaskInputEntry> m_tasks_inputs;
    std::vector<TaskCallbackEntry> m_tasks_callback;

    SignalContainer* m_owner;

    // ANY EVENT versions
    void add_input_on_any_event(BaseTaskInput* task, const TrampolineAny & f) override {
        typedef void (*fct)(void*, EV*);
        add_input_on_event(task, SignalTrampoline{(fct) f.fct,f.call});
    }

    void add_requirement_on_any_event(BaseTaskRequirement* task, const TrampolineAny & f) override {
        typedef void (*fct)(void*, EV*);
        add_requirement_on_event(task, SignalTrampoline{(fct) f.fct,f.call});
    }

};

///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Allocator, public virtual InternalDataOwner, public virtual SignalContainer{
    friend class BaseAllocator;
    friend class ContainerContext;

    template<typename Proxy_t> 
    class Proxy; // defined in BaseNode.h to mitigate includes hell

public:
    InternalSignal<TaskEvent_Connection> signal_connection;
    InternalSignal<TaskEvent_Disconnection> signal_disconnection;

    BaseConnectable()
    : signal_connection(this)
    , signal_disconnection(this)
    {}

    virtual const char * getName() const = 0;

    virtual const char * getHelp() const = 0;

    virtual BaseConnectableOwner * getConnectableOwner() const = 0;

    virtual Iterable<BaseConnectable> connectedTo() const = 0;

    virtual bool isConnectedTo(const BaseConnectable * c) const final {
        for (auto c_to : connectedTo()) {
            if (c_to == c) return true;
        }
        return false;
    }

    bool can_validate_input_path(BaseConnectable * c, std::stringstream* err = nullptr) const;
    bool can_validate_output_path(BaseConnectable * c, std::stringstream *err = nullptr) const;

    void unExportInput(BaseNodeContext * c);
    void unExportOutput(BaseNodeContext * c);

    InputProxy* exportInputToContext(BaseNodeContext * c, std::string name = "", bool existingConnection = false);
    OutputProxy* exportOutputToContext(BaseNodeContext * c, std::string name = "", bool existingConnection = false);

    bool canExportInputToContext(BaseNodeContext * c, std::stringstream* err = nullptr) const;
    bool canExportOutputToContext(BaseNodeContext * c, std::stringstream *err = nullptr) const;

    virtual bool isInputConnectable() const = 0;
    virtual bool isOutputConnectable() const = 0;

    InputProxy* exportInput(std::string name = "");
    OutputProxy* exportOutput(std::string name = "");

    void addConnectionCallback(InternalSignal<TaskEvent_Connection>::SignalTrampoline t) {
        signal_connection.add_callback_on_event(this,t);
    }

    void addDisconnectionCallback(InternalSignal<TaskEvent_Disconnection>::SignalTrampoline t) {
        signal_disconnection.add_callback_on_event(this,t);
    }

    void delConnectionCallback(InternalSignal<TaskEvent_Connection>::SignalTrampoline t) {
        signal_connection.del_callback_on_event(t);
    }

    void delDisconnectionCallback(InternalSignal<TaskEvent_Disconnection>::SignalTrampoline t) {
        signal_disconnection.del_callback_on_event(t);
    }

    // Called after a link was actually connected or disconnected. The core
    // dispatches to interested contexts; ordinary block exports are unaffected.
    void notifyConnectionStateChanged(BaseConnectable* other = nullptr);

protected:
    void validate_input_path(BaseConnectable * c, bool existingConnection = false);
    void validate_output_path(BaseConnectable * c, bool existingConnection = false);
};

class ContainerContext {
    friend class BaseNode;

public:


    class FastAccessor {
    public:
        typedef std::shared_ptr<FastAccessor> SPtr;

        virtual void notify_add(BaseNode * n) = 0;

        virtual void notify_del(BaseNode * n) = 0;

    };

    template<class T>
    class TFastAccessor : public FastAccessor {
    public:

        virtual ~TFastAccessor(){}

        typedef std::shared_ptr<TFastAccessor<T>> SPtr;

        void notify_add(BaseNode * n) override {
            if (auto c = dynamic_cast<T*>(n)) {
                m_objects.push_back(c);
            }
        }

        void notify_del(BaseNode * n) override {
            if (auto c = dynamic_cast<T*>(n)) {
                m_objects.erase(std::remove(m_objects.begin(), m_objects.end(), c), m_objects.end());
            }
        }

        T * find(std::string name) {
            for (auto it=m_objects.cbegin();it!=m_objects.cend();it++) {
                if ((*it)->getName() == name) return *it;
            }
            return NULL;
        }

        auto begin() { return m_objects.begin(); }
        auto end()   { return m_objects.end(); }

        auto begin() const { return m_objects.begin(); }
        auto end()   const { return m_objects.end(); }

        auto cbegin() const { return m_objects.cbegin(); }
        auto cend()   const { return m_objects.cend(); }

        const std::vector<T*>& get() const { return m_objects; }

    private:
        std::vector<T*> m_objects;
    };

    template<class T>
    typename TFastAccessor<T>::SPtr getFastAccess() {
        auto it = m_fast_access.find(typeid(T));
        if (it==m_fast_access.cend()) {
            typename TFastAccessor<T>::SPtr res(new TFastAccessor<T>());
            for (auto n : getNodes()) res->notify_add(n);
            m_fast_access[typeid(T)] = res;
            return res;
        } else {
            return std::reinterpret_pointer_cast<TFastAccessor<T>>(it->second);
        }
    }

    virtual ~ContainerContext() {}

    // ------------------------------------------------------------
    // Generate unique name automatically
    // ------------------------------------------------------------
    inline std::string makeUniqueName(const std::string& base) const
    {
        if (!nameExists(base))
            return base;

        int i = 1;
        while (true)
        {
            std::string candidate = base + "_" + std::to_string(i);
            if (!nameExists(candidate))
                return candidate;
            ++i;
        }
    }

    virtual const char * getName() const = 0;

    virtual bool nameExists(const std::string & n) const = 0;

    void moveNodes(const std::vector<std::shared_ptr<BaseNode> > & vec);

    void moveNodes(const std::vector<BaseNode *> & vec);

    void moveNode(std::shared_ptr<BaseNode> n);

    void moveNode(BaseNode * n);

    virtual Iterable<BaseNode> getNodes() const = 0;
    virtual Iterable<BaseNode> getStaticNodes() const { return makeEmptyIterable<BaseNode>(); }
    virtual Iterable<BaseNode> getDynamicNodes() const { return getNodes(); }

    // Override in a C++ block to define the factories accepted by its creation
    // menu, scene loader and reparenting operations.
    virtual std::vector<std::size_t> getCreationFactoryTypes() const;

    virtual ContainerContext * getParent() const = 0;

    //find lower common ancesor
    static ContainerContext* findLCA(ContainerContext* a, ContainerContext* b) {
        std::vector<ContainerContext*> pa;
        std::vector<ContainerContext*> pb;

        for (; a; a = a->getParent())
            pa.push_back(a);

        for (; b; b = b->getParent())
            pb.push_back(b);

        int i = pa.size() - 1;
        int j = pb.size() - 1;

        ContainerContext* lca = nullptr;

        while (i >= 0 && j >= 0 && pa[i] == pb[j])
        {
            lca = pa[i];
            i--;
            j--;
        }

        return lca;
    }

    inline bool isParent(const ContainerContext * ctx) const {
        for(auto c = this;c != NULL; c = c->getParent()) {
            if (c == ctx) return true;
        }
        return false;
    }

protected:
    std::unordered_map<std::type_index,FastAccessor::SPtr> m_fast_access;

    void moveNodesImpl(const std::vector<std::shared_ptr<BaseNode>>& nodes, bool staticInsertion);
    virtual void storeNodeSPtr(std::shared_ptr<BaseNode> n) = 0;

    virtual void delNodeSPtr(std::shared_ptr<BaseNode> n) = 0;

private:
    virtual std::shared_ptr<BaseNode> findNodeSptr(const core::BaseNode *) const = 0;
};

}
