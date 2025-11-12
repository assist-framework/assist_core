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

class NamedObject {
public:
    virtual const char * getName() const = 0;

};

class BaseLinkContainer {
protected:
    std::vector<BaseDataOut* > m_data_out;
    std::vector<BaseDataLinkIn* > m_links_input;
    std::vector<BaseDataLinkOut* > m_links_output;
    std::vector<BaseDataLinkInOut* > m_links_inoutput;
    std::vector<BaseDataListInput* > m_links_listinput;
    // std::vector<BaseSignalIn* > m_links_signal_in;
    std::vector<BaseSignalOut*> m_signals_out;


    template <typename VEC, typename T>
    void doRegister(VEC& vec, T* d) {
        auto it = std::find(vec.begin(), vec.end(), d);
        if (it == vec.end()) {
            vec.push_back(d);
        }
    }

    template <typename VEC, typename T>
    void doUnregister(VEC& vec, T* d) {
        auto it = std::find(vec.begin(), vec.end(), d);
        if (it != vec.end()) {
            vec.erase(it);
        }
    }


public:

    virtual const char * getName() const = 0;

    virtual const std::string getPath() const = 0;

    const std::vector<BaseDataOut*> & getDataOuts() const { return m_data_out; }

    const std::vector<BaseDataLinkIn*> & getInputLinks() const { return m_links_input; }

    const std::vector<BaseDataLinkOut*> & getOutputLinks() const { return m_links_output; }

    const std::vector<BaseDataLinkInOut*> & getInOutputLinks() const { return m_links_inoutput; }

    // const std::vector<BaseSignalIn*> & getInputSignals() const { return m_links_signal_in; }

    const std::vector<BaseDataListInput*> & getDataListInputs() const { return m_links_listinput; }

    const std::vector<BaseSignalOut*> & getOutputSignals() const { return m_signals_out; }

    // wrappers
    void registerDataOut(BaseDataOut* d)         { doRegister(m_data_out, d); }
    void unregisterDataOut(BaseDataOut* d)       { doUnregister(m_data_out, d); }

    void registerLinkIn(BaseDataLinkIn* d)       { doRegister(m_links_input, d); }
    void unregisterLinkIn(BaseDataLinkIn* d)     { doUnregister(m_links_input, d); }

    void registerLinkOut(BaseDataLinkOut* d)     { doRegister(m_links_output, d); }
    void unregisterLinkOut(BaseDataLinkOut* d)   { doUnregister(m_links_output, d); }

    void registerLinkInOut(BaseDataLinkInOut* d) { doRegister(m_links_inoutput, d); }
    void unregisterLinkInOut(BaseDataLinkInOut* d) { doUnregister(m_links_inoutput, d); }

    void registerListInput(BaseDataListInput* d) { doRegister(m_links_listinput, d); }
    void unregisterListInput(BaseDataListInput* d) { doUnregister(m_links_listinput, d); }

    void registerSignalOut(BaseSignalOut* d)     { doRegister(m_signals_out, d); }
    void unregisterSignalOut(BaseSignalOut* d)   { doUnregister(m_signals_out, d); }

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

///This class is a common class between BaseDataLink and TParams
///It is mainly used to install tasks on connected data
//class DataTaskInstaller {
//public:
    // template<class T>
    // inline void add_input_on_event(BaseLocalTask* t) { this->add_input_on_event(typeid(T),t); }

    // template<class T>
    // inline void del_input_on_event(BaseLocalTask* t) { this->del_input_on_event(typeid(T),t); }

//    virtual void add_input_on_event(const std::type_info & ev, BaseLocalTask* t) = 0;

//    virtual void del_input_on_event(const std::type_info & ev, BaseLocalTask* t) = 0;

//    virtual void add_requirement_on_event(const std::type_info & ev, BaseLocalTask* t) = 0;

//    virtual void del_requirement_on_event(const std::type_info & ev, BaseLocalTask* t) = 0;

//};


class BaseTaskInput {
public:

    virtual unsigned size() const = 0;

    virtual const std::type_info & type(unsigned i) const = 0;

    virtual const void * ptr(unsigned i) const = 0;

    virtual std::string toString(unsigned i) const = 0;

};

class BaseTaskRequirement {
public:

    virtual unsigned size() const = 0;

    virtual const std::type_info & type(unsigned i) const = 0;

    virtual const void * ptr(unsigned i) const = 0;

    virtual std::string toString(unsigned i) const = 0;

};

class BaseLocalTask : public virtual InternalDataOwner, public virtual NamedObject {
public:
    virtual bool isValid() = 0;

    virtual const char * getHelp() const = 0;

    virtual unsigned getExecId() const = 0;

    virtual unsigned long getNbExec() const = 0;

    virtual void stepExecCount() = 0;

    virtual void intall_inputs_on_links() = 0;

    virtual void unintall_inputs_on_links() = 0;

    virtual void unintall_requirements_on_links() = 0;

    virtual bool is_requirement_met() = 0;

    virtual BaseTaskInput * asInput() = 0;

    virtual BaseTaskRequirement * asRequirement() = 0;

protected:
    virtual void updateValidity() = 0;
};

template<class EVENT>
class TaskInput_onEvent : public virtual BaseLocalTask {
public:

    virtual void call_input(EVENT * ev) = 0;
};

template<class EVENT>
class TaskRequirement_onEvent : public virtual BaseLocalTask {
public:

    virtual void call_requirement(EVENT * ev) = 0;
};


class TaskContainer {
public:
    typedef std::shared_ptr<TaskContainer> SPtr;

    virtual ~TaskContainer() {}

    const std::vector<BaseLocalTask*> & getTasks() const { return m_tasks; }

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

    unsigned getExecId(const BaseLocalTask *t) const {
        for (unsigned i=0;i<m_tasks.size();i++) {
            if (m_tasks[i] == t) return i;
        }
        std::cerr << "[WARNING] task " << t->getName() << " not found while searching for id" << std::endl;
        return m_tasks.size();
    }

protected:
    std::vector<BaseLocalTask*> m_tasks;
};

class BaseSignal {
public:

    virtual const std::type_info & getTypeInfo() const = 0;

    virtual void add_requirement_on_event(BaseLocalTask* t) = 0;

    virtual void del_requirement_on_event(BaseLocalTask* t) = 0;

    virtual void add_input_on_event(BaseLocalTask* t) = 0;

    virtual void del_input_on_event(BaseLocalTask* t) = 0;


    //For print debug
    virtual unsigned getNbEvent() const = 0;

    virtual void getInstalledInputsTasks(std::vector<BaseLocalTask*> & tasks) const = 0;

    virtual void getInstalledRequirementsTasks(std::vector<BaseLocalTask*> & req) const = 0;

};

template<class EV>
class Signal : public BaseSignal {
public:

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        EV ev(args...);
        notify(&ev);
    }

    inline void notify(EV * ev) const {
        //execute ALL requirements update
//        std::set<BaseLocalTask*> update;
        for (auto it=m_tasks_requirements.cbegin();it!=m_tasks_requirements.cend();it++) {
            (*it)->call_requirement(ev);

//            if ((*it)->call_requirement(ev)) {
//                update.insert(*it);
//            }
        }

        //update validity for all tasks aking update
//        for (auto it=update.cbegin();it!=update.cend();it++) {
//            (*it)->updateValidity();
//        }

        //new we execute tasks
        //Warning !!! during execution of tasks
        //the following tasks may be uninstalled !
        auto it1=m_tasks_inputs.cbegin();
        while(it1 != m_tasks_inputs.cend()) {
            auto current = it1++;
            (*current)->call_input(ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
        }

        auto it2=m_tasks_inputs_any_signal.cbegin();
        while(it2 != m_tasks_inputs_any_signal.cend()) {
            auto current = it2++;
            (*current)->call_input(ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
        }

        //        //Finally we run callbacks
//        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
//            it->second(ev);
//        }
    }

    inline unsigned getNbEvent() const override {
        unsigned res = 0;

        for (auto it=m_tasks_inputs.cbegin();it!=m_tasks_inputs.cend();it++) {
            res += (*it)->getNbExec();
        }

        return res;
    }

    const std::type_info & getTypeInfo() const override { return typeid(EV); }

    void getInstalledInputsTasks(std::vector<BaseLocalTask*> & tasks) const override {
        for (auto it=m_tasks_inputs.cbegin();it!=m_tasks_inputs.cend();it++) {
            tasks.push_back(*it);
        }
        for (auto it=m_tasks_inputs_any_signal.cbegin();it!=m_tasks_inputs_any_signal.cend();it++) {
            tasks.push_back(*it);
        }
    }

    //For print debug
    void getInstalledRequirementsTasks(std::vector<BaseLocalTask*> & req) const override {
        for (auto it=m_tasks_requirements.cbegin();it!=m_tasks_requirements.cend();it++) {
            req.push_back(*it);
        }
    }

    void add_input_on_event(BaseLocalTask* t) override {
        // TODO : Order is not guarenteed if AnySignals are added with other kind of Event
        if (auto ev_handler = dynamic_cast<TaskInput_onEvent<EV>*>(t)) {
            auto& installed_tasks = m_tasks_inputs;

            // 1 Check if the task is already in the list (ensure uniqueness)
            auto already = std::find(installed_tasks.begin(), installed_tasks.end(), ev_handler);
            if (already != installed_tasks.end())
                return; // Task already registered

            // 2 Find the correct insertion position (keep sorted by ExecId)
            auto insert_pos = std::find_if(
                installed_tasks.begin(), installed_tasks.end(),
                [t](const core::TaskInput_onEvent<EV>* other) {
                    return other->getExecId() > t->getExecId();
                });

            // 3 Insert the task in the correct sorted position
            installed_tasks.insert(insert_pos, ev_handler);
        } else if(auto ev_handler = dynamic_cast<TaskInput_onEvent<TaskEvent>*>(t)) {
            auto& installed_tasks = m_tasks_inputs_any_signal;

            // 1 Check if the task is already in the list (ensure uniqueness)
            auto already = std::find(installed_tasks.begin(), installed_tasks.end(), ev_handler);
            if (already != installed_tasks.end())
                return; // Task already registered

            // 2 Find the correct insertion position (keep sorted by ExecId)
            auto insert_pos = std::find_if(
                installed_tasks.begin(), installed_tasks.end(),
                [t](const core::TaskInput_onEvent<TaskEvent>* other) {
                    return other->getExecId() > t->getExecId();
                });

            // 3 Insert the task in the correct sorted position
            installed_tasks.insert(insert_pos, ev_handler);
        }
    }

    void del_input_on_event(BaseLocalTask* t) override {
        if (auto ev_handler = dynamic_cast<TaskInput_onEvent<EV>*>(t)) {
            // Remove all occurrences of the task from the list
            auto it = m_tasks_inputs.begin();
            while (it != m_tasks_inputs.end()) {
                if (*it == ev_handler) {
                    it = m_tasks_inputs.erase(it); // erase returns the next iterator
                } else {
                    ++it;
                }
            }
        } else if (auto ev_handler = dynamic_cast<TaskInput_onEvent<TaskEvent>*>(t)) {
            // Remove all occurrences of the task from the list
            auto it = m_tasks_inputs_any_signal.begin();
            while (it != m_tasks_inputs_any_signal.end()) {
                if (*it == ev_handler) {
                    it = m_tasks_inputs_any_signal.erase(it); // erase returns the next iterator
                } else {
                    ++it;
                }
            }
        }
    }


    void add_requirement_on_event(BaseLocalTask* t) override {
        if (auto ev_handler = dynamic_cast<TaskRequirement_onEvent<EV>*>(t)) {
            auto& installed_tasks = m_tasks_requirements;

            // 1 Check if the task is already in the list (ensure uniqueness)
            auto already = std::find(installed_tasks.begin(), installed_tasks.end(), ev_handler);
            if (already != installed_tasks.end())
                return; // Task already registered

            // 2 Find the correct insertion position (keep sorted by ExecId)
            auto insert_pos = std::find_if(
                installed_tasks.begin(), installed_tasks.end(),
                [t](const core::TaskRequirement_onEvent<EV>* other) {
                    return other->getExecId() > t->getExecId();
                });

            // 3 Insert the task in the correct sorted position
            installed_tasks.insert(insert_pos, ev_handler);
        }
    }

    void del_requirement_on_event(BaseLocalTask* t) override {
        if (auto ev_handler = dynamic_cast<TaskRequirement_onEvent<EV>*>(t)) {
            // Remove all occurrences of the task from the list
            auto it = m_tasks_requirements.begin();
            while (it != m_tasks_requirements.end()) {
                if (*it == ev_handler) {
                    it = m_tasks_requirements.erase(it); // erase returns the next iterator
                } else {
                    ++it;
                }
            }
        }
    }

//    inline size_t add_callback(std::function<void(EV*)> f) {
//        size_t key = m_callbacks.size();
//        while (m_callbacks.find(key) != m_callbacks.end()) key++;
//        m_callbacks[key] = f;
//        return key;
//    }

//    inline void del_callback(size_t key) {
//        m_callbacks.erase(key);
//    }

private:
    std::list<TaskRequirement_onEvent<EV>*> m_tasks_requirements;
    std::list<TaskInput_onEvent<EV>*> m_tasks_inputs;
    std::list<TaskInput_onEvent<TaskEvent>*> m_tasks_inputs_any_signal; // temporary ? since m_tasks_inputs cannot store them.
//    std::map<size_t,std::function<void(EV*)> > m_callbacks;
};

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class SignalContainer {
public:

    virtual ~SignalContainer() {}

//    inline void add_input_on_event(const std::type_info & type, BaseLocalTask* t) override {
//        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
//            if (type == (*it)->getTypeInfo() )
//                (*it)->add_input_on_event(t);
//        }
//    }

//    inline void del_input_on_event(const std::type_info & type, BaseLocalTask* t) override {
//        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
//            if (type == (*it)->getTypeInfo() )
//                (*it)->del_input_on_event(t);
//        }
//    }

//    inline void add_requirement_on_event(const std::type_info & type, BaseLocalTask* t) override {
//        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
//            if (type == (*it)->getTypeInfo() )
//                (*it)->add_requirement_on_event(t);
//        }
//    }

//    inline void del_requirement_on_event(const std::type_info & type, BaseLocalTask* t) override {
//        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
//            if (type == (*it)->getTypeInfo() )
//                (*it)->del_requirement_on_event(t);
//        }
//    }

//    unsigned getNbEvent() const override {
//        unsigned res = 0;
//        for (auto it = m_signals.cbegin();it!=m_signals.cend();it++) {
//            res+=(*it)->getNbEvent();
//        }
//        return res;
//    }


    void addSignal(BaseSignal * s) {
        m_signals.insert(s);
    }

    const std::set<BaseSignal *> & getSignals() {
        return m_signals;
    }

protected:
    std::set<BaseSignal *> m_signals;
};


///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual InternalDataOwner, public virtual SignalContainer {
    friend class BaseAllocator;
public:

    Signal<TaskEvent_Connection> signal_connection;
    Signal<TaskEvent_Disconnection> signal_disconnection;

    BaseConnectable() {
        addSignal(&signal_connection);
        addSignal(&signal_disconnection);
    }

    virtual const char * getName() const = 0;

    virtual const std::string getOwnerPath() const = 0;

    virtual const char * getHelp() const = 0;

    virtual unsigned getNbEvent() const { return 0; }

//    virtual bool isValid() const = 0;

    virtual Allocator * allocator() = 0;

};

}
