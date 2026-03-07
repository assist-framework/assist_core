#pragma once

#include <cmath>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>
#include <assist/core/model/Allocator.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <vector>
#include <memory>
#include <list>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/factory/TreeFactory.h>
#include <unordered_set>

namespace assist::core {

class Base {
public:

    virtual const std::type_info& getTypeInfo() const = 0;

};

class InternalDataOwner : public virtual Base {
public:

    virtual InternalDataContainer & internalData() = 0;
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

    virtual const std::type_info& getTypeInfo() const = 0;

    virtual const char * getName() const = 0;

    virtual void finalize(BaseLocalTask * t) {
        m_task = t;
    }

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

    virtual const std::type_info& getTypeInfo() const = 0;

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
public:

    TaskPolicy()
    : m_valid(false)
    {}

    inline bool isValid() { return m_valid;}

    const std::vector<BaseTaskInput*> & get_inputs() const {
        return m_inputs;
    }

    const std::vector<BaseTaskRequirement*> & get_requirements() const {
        return m_requirements;
    }

    void updateValidity() {
        bool prev_valid = isValid();

        m_valid = is_requirement_met();

        if (!prev_valid && isValid()) install_inputs_on_links();
        else if (prev_valid && !isValid()) uninstall_inputs_on_links();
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

class BaseLocalTask : public virtual InternalDataOwner, public virtual TaskPolicy, public virtual core::BaseConnectableOwner {
    template<class T>
    friend class Signal;

    friend class SimpleTaskNode;
    friend class TaskNode;

    std::vector<BaseSignalOut*> m_signals_out;

public:

    BaseLocalTask()
    : m_executing(false)
    , m_numberOfExecution(0)
    {}

    virtual const char * getHelp() const = 0;

    inline unsigned long getNbExec() const { return m_numberOfExecution; }

    virtual const char * getName() const = 0;

    virtual unsigned execID() = 0;

    BaseSignalOut* getOutputSignal(const std::string & name);

    const std::vector<BaseSignalOut*> & getOutputSignals() const { return m_signals_out; }

    void registerSignalOut(BaseSignalOut* d);

    void unregisterSignalOut(BaseSignalOut* d);

    virtual std::string getPath() const = 0;

    virtual TaskContainer * getTaskContainer() = 0;

protected:
    bool m_executing;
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
        std::cerr << "Task not found" << std::endl;
        return m_tasks.size();
    }

    virtual std::string getPath() const = 0;

private:
    std::vector<BaseLocalTask*> m_tasks;
};

class BaseLinkContainer : public virtual BaseConnectableOwner {
protected:
    std::vector<BaseDataOut* > m_data_out;
    std::vector<BaseLink*> m_links;

public:

    virtual std::string getPath() const = 0;

    BaseLink* getLink(const std::string & name);

    BaseDataOut* getDataOut(const std::string & name);

    const std::vector<BaseDataOut*> & getDataOuts() const { return m_data_out; }

    const std::vector<BaseLink*> & getLinks() const { return m_links; }

    // wrappers
    void registerDataOut(BaseDataOut* d);
    void unregisterDataOut(BaseDataOut* d);

    void registerLink(BaseLink* d);
    void unregisterLink(BaseLink* d);

};

class BaseSignal;

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class SignalContainer {
public:

    virtual ~SignalContainer() {}

    void addSignal(BaseSignal * s) {
        m_signals.insert(s);
    }

    const std::set<BaseSignal *> & getSignals() {
        return m_signals;
    }

    virtual const char * getName() const = 0;

protected:
    std::set<BaseSignal *> m_signals;
};

class BaseSignal : public Allocator {
    friend class BaseTaskIntaller;
public:
    virtual const std::type_info & getTypeInfo() const = 0;

    virtual std::vector<BaseTaskInput*> getInstalledInputs() const = 0;

    virtual std::vector<Allocator*> getInstalledRequirements() const  = 0;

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

protected:
    friend class TaskInput_OnAnySignal;

    virtual void add_input_on_any_event(BaseTaskInput* key,const TrampolineAny & f) = 0;

    virtual void add_requirement_on_any_event(BaseTaskRequirement* key,const TrampolineAny & f) = 0;

    inline void del_requirement_on_any_event(const TrampolineAny & f) { del_requirement_by_function((void*) f.fct); }

    inline void del_input_on_any_event(const TrampolineAny & f) { del_input_by_function((void*) f.fct); }

    virtual void del_requirement_by_function(void *fct) = 0;

    virtual void del_input_by_function(void *fct) = 0;

};

template<class EV>
class Signal : public BaseSignal {
public:

    using SignalTrampoline = Trampoline<EV>;

    struct TaskInputEntry {
        SignalTrampoline trampoline;
        BaseTaskInput* input;

        bool operator<(TaskInputEntry const& other) const {
            return input->getTask()->execID() < other.input->getTask()->execID();
        }
    };

    struct TaskRequirementEntry {
        SignalTrampoline trampoline;
        Allocator * requirement;
    };

    Signal(SignalContainer* owner)
        : m_owner(owner)
    {
        owner->addSignal(this);
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }

    virtual ~Signal() {
        destroySentinelle();
    }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        EV ev(args...);
        notify(&ev);
    }

    inline void notify(EV* ev) const {
        // REQUIREMENTS (safe, tasks are not removed here)
        for (auto const& e : m_tasks_requirements)
            e.trampoline.fct(e.trampoline.call, ev);

        // INPUTS (these can remove themselves → need iterator-safe loop)
        for (size_t i = 0; i < m_tasks_inputs.size(); ++i) {
            auto const& e = m_tasks_inputs[i];
            auto * task = e.input->getTask();

            if (task->m_executing) {
                std::cerr << "It seems that there is a loop in the calling function... abort !" << std::endl;
                continue;
            }

            auto r = helper::AdvancedTimer::stepBegin(task->getName());
            task->m_executing = true;
            task->m_numberOfExecution++;

            e.trampoline.fct(e.trampoline.call,ev);

            task->m_executing = false;
            helper::AdvancedTimer::stepEnd(r);
        }
    }

    const std::type_info& getTypeInfo() const override {
        return typeid(EV);
    }

    std::vector<BaseTaskInput*> getInstalledInputs() const override {
        std::vector<BaseTaskInput*> res;
        for (unsigned i=0;i<m_tasks_inputs.size();i++)
            res.push_back(m_tasks_inputs[i].input);
        return res;
    }

    std::vector<Allocator*> getInstalledRequirements() const override {
        std::vector<Allocator*> res;
        for (unsigned i=0;i<m_tasks_requirements.size();i++)
            res.push_back(m_tasks_requirements[i].requirement);
        return res;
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

    void add_input_on_event(BaseTaskInput* task, const SignalTrampoline & f) {
        TaskInputEntry e{f,task};
        if (task->getTask()) {
            auto it = std::lower_bound(m_tasks_inputs.begin(), m_tasks_inputs.end(), e);
            m_tasks_inputs.insert(it, e);
        } else {
            m_tasks_inputs.push_back(e);
        }
    }

    inline void del_input_on_event(const SignalTrampoline & f) {
        del_input_by_function((void*)f.fct);
    }

    // Optionnel : suppression par fonction trampoline
    void del_input_by_function(void * f) override {
        m_tasks_inputs.erase(
            std::remove_if(m_tasks_inputs.begin(), m_tasks_inputs.end(),
                [this,f](auto const& e){ return f == (void*) e.trampoline.fct; }),m_tasks_inputs.end());
    }

    // ---- REQUIREMENTS ----
    // Note that Requirement is not necessary since requirement does not have scecific ordering.
    // It is used only to display requirements in the gui
    // void add_requirement_on_event(const SignalTrampoline & f) {
    //     TaskRequirementEntry e{f,NULL};
    //     m_tasks_requirements.push_back(e);
    // }

    inline void del_requirement_on_event(const SignalTrampoline & f) {
        del_requirement_by_function((void*)f.fct);
    }

    void add_requirement_on_event(Allocator * task, const SignalTrampoline & f) {
        TaskRequirementEntry e{f,task};
        m_tasks_requirements.push_back(e);
    }

    void del_requirement_by_function(void * f) override {
        m_tasks_requirements.erase(
            std::remove_if(m_tasks_requirements.begin(), m_tasks_requirements.end(),
                [this,f](auto const& e){ return f == (void*) e.trampoline.fct;}),m_tasks_requirements.end());
    }

    SignalContainer* getOwner() const override {
        return m_owner;
    }

private:
    friend class TaskInput_OnAnySignal;

    std::vector<TaskRequirementEntry> m_tasks_requirements;
    std::vector<TaskInputEntry> m_tasks_inputs;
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


class ContextPath {
    friend class BaseConnectable;

public:

    enum class Type {
        Exit,   // on sort d'un contexte (remonte)
        Enter   // on entre dans un contexte (descend)
    };

    struct Step {
        Type type;
        ContainerContext* context;

        Step(Type t, ContainerContext* ctx)
        : type(t)
        , context(ctx)
        {}
    };

public:

    void addExit(ContainerContext* ctx) {
        addStep(Type::Exit, ctx);
    }

    void addEnter(ContainerContext* ctx) {
        addStep(Type::Enter, ctx);
    }

    const std::vector<Step> & getSteps() { return m_steps; }

private:

    void addStep(Type type, ContainerContext* ctx) {
        m_steps.emplace_back(type, ctx);
    }

private:
    std::vector<Step> m_steps;
};


///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual InternalDataOwner, public virtual SignalContainer, public virtual Allocator {
    friend class BaseAllocator;

    struct GetConnectableFactoryTag{
        static BaseConnectable* defaultHandler(void * /*data*/, const std::type_info & runtime_type,const std::string & name) {
            std::cerr << "[GetConnectableFactory] : Cannot find BaseConnectable for type "
                      << core::helper::NameDecoder::decodeFullName(runtime_type) << " with name " << name
                      << std::endl;
            return NULL;
        }
    };

    struct ConnectFactoryTag{
        static bool defaultHandler(void * /*data*/, const std::type_info & ,void *, const std::type_info & ) {
            return NULL; //no error message it's not invalid
        }
    };

public:

    using GetConnectableFactory = assist::core::TreeFactory<GetConnectableFactoryTag,
                                                            BaseConnectable*, //return
                                                            const std::string & //params
                                                           >;

    using ConnectFactory = assist::core::TreeFactory<ConnectFactoryTag,
                                                     bool, //return
                                                     void * //param
                                                    >;

    Signal<TaskEvent_Connection> signal_connection;
    Signal<TaskEvent_Disconnection> signal_disconnection;

    BaseConnectable()
    : signal_connection(this)
    , signal_disconnection(this)
    {}

    virtual const char * getName() const = 0;

    virtual const char * getHelp() const = 0;

    virtual BaseConnectableOwner * getConnectableOwner() const = 0;

    template<class T1,class T2>
    static inline bool connect(T1 * a,T2 * b) {
        if constexpr (std::is_base_of_v<BaseDataLinkIn, T1> && std::is_base_of_v<BaseDataOut, T2>) {
            a->connect(b);
            return true;
        } else if constexpr (std::is_base_of_v<BaseDataOut, T1> && std::is_base_of_v<BaseDataLinkIn, T2>) {
            b->connect(a);

            //... continue with all known types
        } else {
            //Fallback on factory
            //Create container that can be dynamic_cast in the factory function
            //test both sides
            if (ConnectFactory::invoke(a,b,typeid(T2))) return true;
            if (ConnectFactory::invoke(b,a,typeid(T1))) return true;

            std::cerr << "[ConnectFactory] : Cannot connect "
                      << core::helper::NameDecoder::decodeFullName(typeid(T1)) << " with " << core::helper::NameDecoder::decodeFullName(typeid(T2)) << std::endl;

            return false;
        }
    }

protected:

    bool validate_input_path(BaseConnectable * c);

    bool validate_output_path(BaseConnectable * c);
};


/// Parent class for TaskInputs which expose a connectable pin
class TaskInput_BaseConnectable : public virtual BaseTaskInput, public virtual BaseConnectable {
public:

    virtual const char* getName() const override = 0;

    const std::type_info& getTypeInfo() const override = 0;

    bool isConnected(const BaseSignal *s) {
        return m_connected.count((BaseSignal *)s);
    }

    virtual bool canConnect(const BaseSignal *) = 0;

    virtual void connect(BaseSignal *) = 0;

    virtual void disconnect(BaseSignal *) = 0;

    const std::unordered_set<BaseSignal*> & getConnectectedSignals() const { return m_connected; }

protected:
    std::unordered_set<BaseSignal*> m_connected;
};

class ContainerContext {
public:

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

    virtual std::string getPath(const std::string & c) const = 0;

    virtual std::shared_ptr<core::BaseNode> getNodeSptr(BaseNode * node) = 0;

    virtual void addNode(std::shared_ptr<BaseNode> n) = 0;

    virtual void delNode(std::shared_ptr<BaseNode> n) = 0;

    virtual const std::vector<std::shared_ptr<BaseNode> > & getNodes() = 0;

    virtual ContainerContext * getParent() = 0;

    virtual BaseBlockAccessorInput * exportInput(BaseConnectable * ) = 0;

    virtual BaseBlockAccessorOutput * exportOutput(BaseConnectable * ) = 0;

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
};

}
