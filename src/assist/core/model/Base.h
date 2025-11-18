#pragma once

#include <cmath>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>
#include <assist/core/model/Allocator.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <vector>
#include <memory>
#include <list>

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

class BaseTaskInput;
class BaseTaskRequirement;

class BaseLocalTask : public virtual InternalDataOwner {
public:
    BaseLocalTask() :
        m_valid(false)
    {}

    inline bool isValid() { return m_valid; }

    virtual const char * getHelp() const = 0;

    virtual unsigned getExecId() const = 0;

    virtual unsigned long getNbExec() const = 0;

    virtual void stepExecCount() = 0;

    virtual BaseTaskInput * asInput() = 0;

    virtual BaseTaskRequirement * asRequirement() = 0;

    virtual const char * getName() const = 0;

    virtual void updateValidity() = 0;
protected:
    bool m_valid;
};

class BaseTaskInput : public virtual BaseLocalTask {
public:

    virtual unsigned size() const = 0;

    virtual const std::type_info & type(unsigned i) const = 0;

    virtual const void * ptr(unsigned i) const = 0;

    virtual std::string toString(unsigned i) const = 0;

    // virtual BaseLocalTask * getFromName(const std::string & name) = 0;

    virtual void install_inputs_on_links() = 0;

    virtual void uninstall_inputs_on_links() = 0;

};

class BaseTaskRequirement : public virtual BaseLocalTask {
public:

    virtual unsigned size() const = 0;

    virtual const std::type_info & type(unsigned i) const = 0;

    virtual const void * ptr(unsigned i) const = 0;

    virtual std::string toString(unsigned i) const = 0;

};


class BaseLinkContainer {
protected:
    std::vector<BaseDataOut* > m_data_out;
    std::vector<BaseDataLinkIn* > m_links_input;
    std::vector<BaseDataLinkOut* > m_links_output;
    std::vector<BaseDataLinkInOut* > m_links_inoutput;
    std::vector<BaseDataListInput* > m_links_listinput;
    std::vector<BaseSignalOut*> m_signals_out;
    std::vector<BaseLocalTask*> m_tasks;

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

    const std::vector<BaseLocalTask*> & getTasks() const { return m_tasks; }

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

    void register_task(BaseLocalTask *t);
    void unregister_task(BaseLocalTask *t);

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


    unsigned getExecId(const BaseLocalTask *t) const {
        for (unsigned i=0;i<m_tasks.size();i++) {
            if (m_tasks[i] == t) return i;
        }
        std::cerr << "[WARNING] task " << t->getName() << " not found while searching for id" << std::endl;
        return m_tasks.size();
    }
};

class BaseSignal;

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class SignalContainer : public virtual InternalDataOwner {
public:

    virtual ~SignalContainer() {}

    void addSignal(BaseSignal * s) {
        m_signals.insert(s);
    }

    const std::set<BaseSignal *> & getSignals() {
        return m_signals;
    }


    virtual Allocator * allocator() = 0;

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

    typedef std::function<void(TaskEvent*)> AnyCallback_t;

    virtual void add_input_on_any_event(BaseLocalTask* key,AnyCallback_t f) = 0;

    virtual void add_requirement_on_any_event(BaseLocalTask* key,AnyCallback_t f) = 0;
};

template<class EV>
class Signal : public BaseSignal {
public:

    typedef std::function<void(EV*)> Callback_t;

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
        //execute ALL requirements update
        for (auto it=m_tasks_requirements.cbegin();it!=m_tasks_requirements.cend();it++) {
            const Callback_t & func = it->second;
            func(ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
        }

        //now we execute tasks
        //Warning !!! during execution of tasks
        //the following tasks may be uninstalled !
        auto it1=m_tasks_inputs.cbegin();
        while(it1 != m_tasks_inputs.cend()) {
            auto current = it1++;
            const Callback_t & func = current->second;
            func(ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
        }

        auto it_fwd=m_callbacks.cbegin();
        while(it_fwd != m_callbacks.cend()) {
            auto current = it_fwd++;
            current->second();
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

    void add_input_on_event(BaseLocalTask* key,Callback_t f) {
        m_tasks_inputs[key] = f;
    }

    void del_input_on_event(BaseLocalTask* key) override {
        m_tasks_inputs.erase(key);
    }


    void add_requirement_on_event(BaseLocalTask* key,Callback_t f) {
        m_tasks_requirements[key] = f;
    }

    void del_requirement_on_event(BaseLocalTask* key) override {
        m_tasks_requirements.erase(key);
    }

    inline SignalContainer* getOwner() const override {
        return m_owner;
    }

    inline size_t add_callback(std::function<void()> f) {
        size_t key = m_callbacks.size();
        while (m_callbacks.find(key) != m_callbacks.end()) key++;
        m_callbacks[key] = f;
        return key;
    }

    inline void del_callback(size_t key) {
        m_callbacks.erase(key);
    }

private:
    friend class TaskInput_OnAnySignal;

    std::map<BaseLocalTask*,Callback_t> m_tasks_requirements;
    std::map<BaseLocalTask*,Callback_t> m_tasks_inputs;
    std::map<size_t,std::function<void()> > m_callbacks;

    SignalContainer* m_owner;

    void add_input_on_any_event(BaseLocalTask* key, AnyCallback_t f) override {
        m_tasks_inputs[key] = (Callback_t) f;
    }

    void add_requirement_on_any_event(BaseLocalTask* key, AnyCallback_t f) override {
        m_tasks_requirements[key] = (Callback_t) f;
    }
};


///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual SignalContainer {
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
