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
public:

    virtual ~BaseTaskInput() {}

    virtual std::string toString() const = 0;

    virtual void install() = 0;

    virtual void uninstall() = 0;

    inline BaseLocalTask * getTask() { return m_task; }

    virtual const std::type_info& typeInfo() const = 0;

    virtual const char * getName() const = 0;

private:
    BaseLocalTask * m_task;

};

class BaseTaskRequirement {
    friend class BaseTaskPolicy;
public:

    virtual ~BaseTaskRequirement() {}

    virtual std::string toString() const = 0;

    virtual bool canExecute() = 0;

    inline BaseLocalTask * getTask() { return m_task; }

    virtual const std::type_info& typeInfo() const = 0;
private:
    BaseLocalTask * m_task;
};

template<typename T>
struct member_traits;

// spécialisation pour méthode membre
template<typename C, typename R, typename Arg>
struct member_traits<R(C::*)(Arg*)> {
    using class_type = C;
    using arg_type = Arg;
};

template<auto Method>
constexpr auto make_trampoline() {
    using Traits = member_traits<decltype(Method)>;
    using T = typename Traits::class_type;
    using EV = typename Traits::arg_type;

    return [](void* obj, EV* ev) {
        T* object = static_cast<T*>(obj);
        (object->*Method)(ev);
    };
}

class BaseTaskPolicy {
public:

    BaseTaskPolicy()
    : m_valid(false)
    {}

    virtual ~BaseTaskPolicy() {
        uninstall_inputs_on_links();
        for (unsigned i=0;i<m_inputs.size();i++) delete m_inputs[i];
        for (unsigned i=0;i<m_requirements.size();i++) delete m_requirements[i];
    }

    virtual BaseLocalTask * getTask() = 0;

    inline bool isValid() { return m_valid;}

    const std::vector<BaseTaskInput*> & get_inputs() const { return m_inputs; }

    const std::vector<BaseTaskRequirement*> & get_requirements() const { return m_requirements; }

    void updateValidity() {
        bool prev_valid = isValid();

        m_valid = is_requirement_met();

        if (!prev_valid && isValid()) install_inputs_on_links();
        else if (prev_valid && !isValid()) uninstall_inputs_on_links();
    }

    bool is_requirement_met() {
        for (unsigned i=0;i<m_requirements.size();i++) {
            if (! m_requirements[i]->canExecute()) return false;
        }
        return true;
    }

    void invalidate() {
        m_valid = false;
        uninstall_inputs_on_links();
    }


protected:
    bool m_valid;
    std::vector<BaseTaskInput*> m_inputs;
    std::vector<BaseTaskRequirement*> m_requirements;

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

    void addInput(BaseTaskInput * in) {
        in->m_task = getTask();
        m_inputs.push_back(in);
    }

    void addRequirement(BaseTaskRequirement * req) {
        req->m_task = getTask();
        m_requirements.push_back(req);
    }

};

class BaseLocalTask : public virtual InternalDataOwner {
    template<class T>
    friend class Signal;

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

protected:
    bool m_executing;
    unsigned long m_numberOfExecution;

    typedef void (*Trampoline)(void*, void*);

    inline void execute(void * arg,const Trampoline & func,void * call_object) {
        if (m_executing) {
            std::cerr << "It seems that there is a loop in the calling function... abort !" << std::endl;
            return;
        }

        auto r = helper::AdvancedTimer::stepBegin(getName());
        m_executing = true;
        m_numberOfExecution++;
        func(call_object,arg);
        m_executing = false;
        helper::AdvancedTimer::stepEnd(r);
    }
};



class TaskContainer {
public:

    void register_task(BaseLocalTask *t) {
        m_tasks.push_back(t);
    }

    void unregister_task(BaseLocalTask *t) {
        for (auto it = m_tasks.cbegin(); it != m_tasks.cend(); ++it) {
            if (*it == t) {
                m_tasks.erase(it);
                return;
            }
        }
    }

    const std::vector<BaseLocalTask*> & getTasks() const { return m_tasks; }

private:
    std::vector<BaseLocalTask*> m_tasks;
};

class BaseLinkContainer {
protected:
    std::vector<BaseDataOut* > m_data_out;
    std::vector<BaseDataLinkIn* > m_links_input;
    std::vector<BaseDataLinkOut* > m_links_output;
    std::vector<BaseDataLinkInOut* > m_links_inoutput;
    std::vector<BaseDataListInput* > m_links_listinput;
    std::vector<BaseSignalOut*> m_signals_out;


public:

    virtual const std::string getPath() const = 0;

    BaseDataLinkIn* getInputLink(const std::string & name);

    BaseDataLinkOut* getOutputLink(const std::string & name);

    BaseDataLinkInOut* getInOutputLink(const std::string & name);

    BaseSignalOut* getOutputSignal(const std::string & name);

    BaseDataListInput* getDataListInput(const std::string & name);

    BaseDataOut* getDataOut(const std::string & name);

    const std::vector<BaseDataOut*> & getDataOuts() const { return m_data_out; }

    const std::vector<BaseDataLinkIn*> & getInputLinks() const { return m_links_input; }

    const std::vector<BaseDataLinkOut*> & getOutputLinks() const { return m_links_output; }

    const std::vector<BaseDataLinkInOut*> & getInOutputLinks() const { return m_links_inoutput; }

    const std::vector<BaseDataListInput*> & getDataListInputs() const { return m_links_listinput; }

    const std::vector<BaseSignalOut*> & getOutputSignals() const { return m_signals_out; }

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

    void registerSignalOut(BaseSignalOut* d);
    void unregisterSignalOut(BaseSignalOut* d);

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

    inline BaseInitLink initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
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

    virtual Allocator * allocator() = 0;

    virtual void notify_signal_event(const BaseSignal *) {}

    virtual void forward_signal_event(const BaseSignal *) {}

protected:
    std::set<BaseSignal *> m_signals;
};

class BaseSignal {
public:


    virtual const std::type_info & getTypeInfo() const = 0;

    virtual void getInstalledInputsTasks(std::vector<BaseLocalTask*> & tasks) const = 0;

    virtual void getInstalledRequirementsTasks(std::vector<BaseLocalTask*> & req) const = 0;

    virtual SignalContainer* getOwner() const = 0;

    virtual void del_requirement_on_event(BaseLocalTask* key) = 0;

    virtual void del_input_on_event(BaseLocalTask* key) = 0;

protected:
    friend class TaskInput_OnAnySignal;

    typedef void (*AnyTrampoline)(void*, core::TaskEvent*);

    virtual void add_input_on_any_event(BaseLocalTask* key,AnyTrampoline f,void * call) = 0;

    virtual void add_requirement_on_any_event(BaseLocalTask* key,AnyTrampoline f,void * call) = 0;
};

template<class EV>
class Signal : public BaseSignal {
public:

    typedef void (*Trampoline)(void*, EV*);

    typedef struct {
        // BaseLocalTask * m_task;
        BaseLocalTask::Trampoline m_function;
        void * m_this;
    } CallFunction;

    Signal(SignalContainer* owner)
    : m_owner(owner) {
        owner->addSignal(this);
    }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        EV ev(args...);
        notify(&ev);
    }

    inline void notify(EV * ev) const {
        call_tasks_update(ev);
        m_owner->notify_signal_event(this);
        for (auto it_fwd=m_signal_forward.cbegin();it_fwd != m_signal_forward.cend();it_fwd++) {
            (*it_fwd)->forward(ev);
        }
    }

    const std::type_info & getTypeInfo() const override { return typeid(EV); }

    void getInstalledInputsTasks(std::vector<BaseLocalTask*> & tasks) const override {
        for (auto it=m_tasks_inputs.cbegin();it!=m_tasks_inputs.cend();it++) {
            tasks.push_back(it->first);
        }
    }

    //For print debug
    void getInstalledRequirementsTasks(std::vector<BaseLocalTask*> & req) const override {
        for (auto it=m_tasks_requirements.cbegin();it!=m_tasks_requirements.cend();it++) {
            req.push_back(it->first);
        }
    }

    void add_input_on_event(BaseLocalTask* key,Trampoline f,void * call) {
        m_tasks_inputs[key] = {(BaseLocalTask::Trampoline) f,call};
    }

    void del_input_on_event(BaseLocalTask* key) override {
        m_tasks_inputs.erase(key);
    }


    void add_requirement_on_event(BaseLocalTask* key,Trampoline f,void * call) {
        m_tasks_requirements[key] = {(BaseLocalTask::Trampoline) f,call};
    }

    void del_requirement_on_event(BaseLocalTask* key) override {
        m_tasks_requirements.erase(key);
    }

    inline SignalContainer* getOwner() const override {
        return m_owner;
    }

    inline void connect(Signal<EV> * s) {
        m_signal_forward.insert(s);
    }

    inline void disconnect(Signal<EV> * s) {
        m_signal_forward.erase(s);
    }

private:
    friend class TaskInput_OnAnySignal;

    std::map<BaseLocalTask*,CallFunction> m_tasks_requirements;
    std::map<BaseLocalTask*,CallFunction> m_tasks_inputs;
    std::set<Signal<EV>*> m_signal_forward;
    SignalContainer* m_owner;

    void add_input_on_any_event(BaseLocalTask* key, AnyTrampoline f,void * call) override {
        m_tasks_inputs[key] = {(BaseLocalTask::Trampoline) f,call};
    }

    void add_requirement_on_any_event(BaseLocalTask* key, AnyTrampoline f,void * call) override {
        m_tasks_requirements[key] = {(BaseLocalTask::Trampoline) f,call};
    }

    inline void call_tasks_update(EV * ev) const {
        //execute ALL requirements update
        for (auto it=m_tasks_requirements.cbegin();it!=m_tasks_requirements.cend();it++) {
            it->second.m_function(it->second.m_this, ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
        }

        //now we execute tasks
        //Warning !!! during execution of tasks
        //the following tasks may be uninstalled !
        auto it1=m_tasks_inputs.cbegin();
        while(it1 != m_tasks_inputs.cend()) {
            auto current = it1++;
            //Task execution
            current->first->execute(ev,current->second.m_function,current->second.m_this);
        }
    }

    void forward(EV * ev) const {
        call_tasks_update(ev);
        m_owner->forward_signal_event(this);
        for (auto it_fwd=m_signal_forward.cbegin();it_fwd != m_signal_forward.cend();it_fwd++) {
            (*it_fwd)->forward(ev);
        }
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

};

}
