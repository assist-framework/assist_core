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

namespace assist::core {

class Base {
public:

    virtual const std::type_info& getTypeInfo() const = 0;

    Base * toBase() { return this; }
};

class InternalDataOwner : public virtual Base {
public:

    virtual InternalDataContainer & internalData() = 0;
};

class BaseTaskInput {
    friend class BaseTaskPolicy;
    friend class LocalTask;
public:

    BaseTaskInput()
    : m_task(NULL) {}

    virtual ~BaseTaskInput() {}

    virtual std::string toString() const = 0;

    virtual void install() = 0;

    virtual void uninstall() = 0;

    inline BaseLocalTask * getTask() { return m_task; }

    virtual const std::type_info& typeInfo() const = 0;

    virtual const char * getName() const = 0;

    virtual void finalize(BaseLocalTask * t) {
        m_task = t;
    }

protected:

    BaseLocalTask * m_task;
};

class BaseTaskRequirement {
    friend class BaseTaskPolicy;
    friend class LocalTask;
public:

    BaseTaskRequirement()
    : m_task(NULL) {}

    virtual ~BaseTaskRequirement() {}

    virtual std::string toString() const = 0;

    virtual bool canExecute() = 0;

    inline BaseLocalTask * getTask() { return m_task; }

    virtual const std::type_info& typeInfo() const = 0;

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

class BaseTaskPolicy {
public:

    BaseTaskPolicy()
    : m_valid(false)
    {}

    // virtual ~BaseTaskPolicy() {
    //     uninstall_inputs_on_links();
    // }

    virtual BaseLocalTask * getTask() = 0;

    inline bool isValid() { return m_valid;}

    std::vector<BaseTaskInput*> get_inputs() const {
        std::vector<BaseTaskInput*> res;
        for (unsigned i=0;i<m_inputs.size();i++)
            res.push_back(m_inputs[i].get());
        return res;
    }

    std::vector<BaseTaskRequirement*> get_requirements() const {
        std::vector<BaseTaskRequirement*> res;
        for (unsigned i=0;i<m_requirements.size();i++)
            res.push_back(m_requirements[i].get());
        return res;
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

    void finalize(BaseLocalTask* task) {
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
    std::vector<std::shared_ptr<BaseTaskInput>> m_inputs;
    std::vector<std::shared_ptr<BaseTaskRequirement>> m_requirements;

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

    void addInput(std::shared_ptr<BaseTaskInput> in) {
        m_inputs.push_back(in);
    }

    // template<typename Input_t, typename ... Args_t>
    // void addInput(Args_t&& ... input_args) {
    //     std::shared_ptr<BaseTaskInput> sptr(new typename Input_t::Policy(std::forward<Args_t&&>(input_args)...));
    //     m_inputs.push_back(std::move(sptr));
    // }

    void addRequirement(std::shared_ptr<BaseTaskRequirement> req) {
        m_requirements.push_back(req);
    }

    // template<typename Req_t, typename ... Args_t>
    // void addRequirement(Args_t&& ... requirement_args) {
    //     std::shared_ptr<BaseTaskRequirement> sptr(new typename Req_t::Policy(std::forward<Args_t&&>(requirement_args)...));
    //     m_requirements.push_back(std::move(sptr));
    // }

};

class BaseLocalTask : public virtual InternalDataOwner {
    template<class T>
    friend class Signal;

    std::vector<BaseSignalOut*> m_signals_out;

public:


    BaseLocalTask()
    : m_executing(false)
    , m_numberOfExecution(0)
    {}

    inline bool isValid() { return getPolicy()->isValid();}

    virtual const char * getHelp() const = 0;

    inline unsigned long getNbExec() const { return m_numberOfExecution; }

    virtual BaseTaskPolicy * getPolicy() = 0;

    virtual const char * getName() const = 0;

    inline void updateValidity() { getPolicy()->updateValidity();}

    virtual unsigned execID() = 0;

    BaseSignalOut* getOutputSignal(const std::string & name);

    const std::vector<BaseSignalOut*> & getOutputSignals() const { return m_signals_out; }

    void registerSignalOut(BaseSignalOut* d);

    void unregisterSignalOut(BaseSignalOut* d);

    virtual std::string getPath() const = 0;

protected:
    bool m_executing;
    unsigned long m_numberOfExecution;

};

class TaskContainer {
public:

    void register_task(BaseLocalTask *t) {
        m_tasks.push_back(t);
    }

    void unregister_task(BaseLocalTask *t) {
        for (auto it = m_tasks.begin(); it != m_tasks.end(); ) {
            if (*it == t) {
                it = m_tasks.erase(it);
            } else {
                ++it;
            }
        }

        for (auto it = m_dynamic_tasks.begin(); it != m_dynamic_tasks.end(); ) {
            if ((*it).get() == t) {
                it = m_dynamic_tasks.erase(it);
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

    template<class TASK,class... Args>
    TASK * installTask(const char * sub_name, const char * desc,Args... args) {
        std::shared_ptr<TASK> task(new TASK(args...));
        m_dynamic_tasks.push_back(task);
        init_task(task.get(),sub_name,desc);
        return task.get();
    }

    virtual std::string getPath() const = 0;

private:
    std::vector<BaseLocalTask*> m_tasks;
    std::vector<std::shared_ptr<BaseLocalTask>> m_dynamic_tasks;

    void init_task(LocalTask * task,const char * sub_name, const char * desc);
};

class BaseLinkContainer {
protected:
    std::vector<BaseDataOut* > m_data_out;
    std::vector<BaseDataLinkIn* > m_links_input;
    std::vector<BaseDataLinkOut* > m_links_output;
    std::vector<BaseDataLinkInOut* > m_links_inoutput;
    std::vector<BaseDataListInput* > m_links_listinput;

public:

    virtual std::string getPath() const = 0;

    BaseDataLinkIn* getInputLink(const std::string & name);

    BaseDataLinkOut* getOutputLink(const std::string & name);

    BaseDataLinkInOut* getInOutputLink(const std::string & name);

    BaseDataListInput* getDataListInput(const std::string & name);

    BaseDataOut* getDataOut(const std::string & name);

    const std::vector<BaseDataOut*> & getDataOuts() const { return m_data_out; }

    const std::vector<BaseDataLinkIn*> & getInputLinks() const { return m_links_input; }

    const std::vector<BaseDataLinkOut*> & getOutputLinks() const { return m_links_output; }

    const std::vector<BaseDataLinkInOut*> & getInOutputLinks() const { return m_links_inoutput; }

    const std::vector<BaseDataListInput*> & getDataListInputs() const { return m_links_listinput; }

    // wrappers
    void registerDataOut(BaseDataOut* d);
    void unregisterDataOut(BaseDataOut* d);

    void registerLinkIn(BaseDataLinkIn* d);
    void unregisterLinkIn(BaseDataLinkIn* d);

    void registerLinkOut(BaseDataLinkOut* d);
    void unregisterLinkOut(BaseDataLinkOut* d);

    void registerLinkInOut(BaseDataLinkInOut* d);
    void unregisterLinkInOut(BaseDataLinkInOut* d);

    void registerListInput(BaseDataListInput* d);
    void unregisterListInput(BaseDataListInput* d);


    inline BaseInitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    template<class T>
    inline BaseInitLink initLink(DataLinkIn<T> * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    template<class T>
    inline BaseInitLink initLink(DataLinkOut<T> * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    template<class T>
    inline InitLinkValue<T> initLink(DataLinkInOut<T> * /*l*/, const T & v, const char * name, const char * help) {
        return InitLinkValue<T>(v,name,help,this);
    }

    template<class T>
    inline InitLinkDefault<T> initLink(DataLinkInOut<T> * /*l*/, const char * name, const char * help) {
        return InitLinkDefault<T>(name,help,this);
    }

    template<class T>
    inline BaseInitLink initLink(DataListInput<T> * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    template<class T>
    inline InitDataOutValue<T> initDataOut(DataOut<T> * , const T & v, const char * name, const char * help) {
        return InitDataOutValue<T>(v,name,help,this);
    }

    template<class T>
    inline InitDataOutDefault<T> initDataOut(DataOut<T> * , const char * name, const char * help) {
        return InitDataOutDefault<T>(name,help,this);
    }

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

protected:
    std::set<BaseSignal *> m_signals;
};

class BaseSignal {
public:
    virtual const std::type_info & getTypeInfo() const = 0;

    virtual std::vector<BaseTaskInput*> getInstalledInputs() const = 0;

    virtual std::vector<BaseTaskRequirement*> getInstalledRequirements() const  = 0;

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
        BaseTaskRequirement* requirement;
    };

    Signal(SignalContainer* owner)
        : m_owner(owner)
    {
        owner->addSignal(this);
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

    std::vector<BaseTaskRequirement*> getInstalledRequirements() const override {
        std::vector<BaseTaskRequirement*> res;
        for (unsigned i=0;i<m_tasks_requirements.size();i++)
            res.push_back(m_tasks_requirements[i].requirement);
        return res;
    }

    // ---- INPUTS ----

    inline bool hasTrampolineRequirement(const SignalTrampoline & f) {
        for (unsigned i=0;i<m_tasks_inputs.size();i++)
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
                [f](auto const& e){ return f == (void*) e.trampoline.fct; }),
            m_tasks_inputs.end()
        );
    }

    // ---- REQUIREMENTS ----
    // Note that Requirement is not necessary since requirement does not have scecific ordering.
    // It is used only to display requirements in the gui
    void add_requirement_on_event(const SignalTrampoline & f) {
        TaskRequirementEntry e{f,NULL};
        m_tasks_requirements.push_back(e);
    }

    inline void del_requirement_on_event(const SignalTrampoline & f) {
        del_requirement_by_function((void*)f.fct);
    }

    void add_requirement_on_event(BaseTaskRequirement * task, const SignalTrampoline & f) {
        TaskRequirementEntry e{f,task};
        m_tasks_requirements.push_back(e);
    }

    void del_requirement_by_function(void * f) override {
        m_tasks_requirements.erase(
            std::remove_if(m_tasks_requirements.begin(), m_tasks_requirements.end(),
                [f](auto const& e){ return f == (void*) e.trampoline.fct; }),
            m_tasks_requirements.end()
        );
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

///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual InternalDataOwner, public virtual SignalContainer {
    friend class BaseAllocator;
public:

    Signal<TaskEvent_Connection> signal_connection;
    Signal<TaskEvent_Disconnection> signal_disconnection;

    BaseConnectable() :
        signal_connection(this),
        signal_disconnection(this)
    {}

    virtual const std::string getOwnerPath() const = 0;

    virtual const char * getName() const = 0;

    virtual const char * getHelp() const = 0;

    virtual Allocator * allocator() = 0;
};

}
