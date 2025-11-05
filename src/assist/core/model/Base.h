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

class ConnectableIterator {
public:
    typedef std::shared_ptr<ConnectableIterator> SPtr;

    class BaseConectableContainer {
    public:
        typedef std::shared_ptr<BaseConectableContainer> SPtr;

        virtual BaseConnectable * get() = 0;

        virtual bool end() = 0;

        virtual void next() = 0;
    };

    template<class T>
    class ConectableContainerVec : public BaseConectableContainer {
    public:

        ConectableContainerVec(std::vector<T*> & vec)
        : m_data(vec)
        , m_id(0) {}

        BaseConnectable * get() override { return m_data[m_id]; }

        bool end() override { return m_id>=m_data.size(); }

        void next() { m_id++; }

    private:
        std::vector<T*> & m_data;
        unsigned m_id;
    };

    template<class T>
    class ConectableContainerSet : public BaseConectableContainer {
    public:

        ConectableContainerSet(std::set<T*> & vec)
        : m_data(vec) {
            m_it = m_data.cbegin();
        }

        BaseConnectable * get() override { return (*m_it); }

        bool end() override { return m_it == m_data.cend(); }

        void next() override { m_it++; }

    private:
        typename std::set<T*> & m_data;
        typename std::set<T*>::const_iterator m_it;
    };

    ConnectableIterator(std::vector<BaseConectableContainer::SPtr> c)
    : m_containers(c) {
        //Point to the first container not empty
        m_container_id=0;
        while(m_container_id<m_containers.size() && m_containers[m_container_id]->end()) {
            m_container_id++;
        }
    }

    template<class T>
    static BaseConectableContainer::SPtr create_container(std::set<T*> & vec) {
        return BaseConectableContainer::SPtr(new ConectableContainerSet<T>(vec));
    }

    template<class T>
    static BaseConectableContainer::SPtr create_container(std::vector<T*> & vec) {
        return BaseConectableContainer::SPtr(new ConectableContainerVec<T>(vec));
    }

    BaseConnectable * get() {
        return m_containers[m_container_id]->get();
    }

    bool end() {
        if (m_container_id>=m_containers.size()) return true;
        if (m_container_id<m_containers.size()-1) return false;
        const auto& current_container = m_containers[m_container_id];
        return current_container->end();
    }

    void next() {
        if (m_container_id>=m_containers.size()) return;

        const auto& current_container = m_containers[m_container_id];
        current_container->next();

        if (current_container->end()) {
            m_container_id++;
            while(m_container_id<m_containers.size() && m_containers[m_container_id]->end()) {
                m_container_id++;
            }
        }
    }

    const std::vector<BaseConectableContainer::SPtr> & getContainers() { return m_containers; }

private:
    std::vector<BaseConectableContainer::SPtr> m_containers;
    unsigned m_container_id;
};

class BaseLinkContainer : public virtual NamedObject, public virtual Initializer {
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

    // void registerSignalIn(BaseSignalIn* d)       { doRegister(m_links_signal_in, d); }
    // void unregisterSignalIn(BaseSignalIn* d)     { doUnregister(m_links_signal_in, d); }

    void registerSignalOut(BaseSignalOut* d)     { doRegister(m_signals_out, d); }
    void unregisterSignalOut(BaseSignalOut* d)   { doUnregister(m_signals_out, d); }

    ConnectableIterator::SPtr getConnectableIterator();

    // inline BaseInitLink initSignal(BaseSignalIn * /*l*/, const char * name, const char * help) {
    //     return BaseInitLink(name,help,this);
    // }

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
class DataTaskInstaller {
public:

    virtual void add_task_on_event(BaseLocalTask* t) = 0;

    virtual void del_task_on_event(BaseLocalTask* t) = 0;

};

class BaseTaskInput;
class BaseTaskRequirement;

class BaseLocalTask : public InternalDataOwner, public virtual NamedObject {
public:
    virtual void updateValidity() = 0;

    virtual bool isValid() = 0;

    virtual const char * getHelp() const = 0;

    virtual unsigned getExecId() const = 0;

    virtual unsigned long getNbExec() const = 0;

    virtual unsigned long getNumberOfExecution() const = 0;

    virtual void setExecId(unsigned i) = 0;

    virtual void stepExecCount() = 0;

    virtual BaseTaskInput * asInput() = 0;

    virtual BaseTaskRequirement * asRequirement() = 0;
};

class BaseTaskInput : public virtual BaseLocalTask {
public:
    virtual void intall_inputs_on_links() = 0;

    virtual void unintall_inputs_on_links() = 0;

    virtual unsigned get_input_size() const = 0;

    virtual const std::type_info & get_input_type(unsigned i) const = 0;

    virtual std::string get_input_string(unsigned i) const = 0;

};

class BaseTaskRequirement : public virtual BaseLocalTask {
public:
    virtual void unintall_requirements_on_links() = 0;

    virtual bool is_requirement_met() = 0;

    virtual unsigned get_requirement_size() const = 0;

    virtual const std::type_info & get_requirement_type(unsigned i) const = 0;

    virtual std::string get_requirement_string(unsigned i) const = 0;

};

template<class EVENT>
class TaskInput_onEvent : public virtual BaseTaskInput {
public:

    virtual ~TaskInput_onEvent() {}

    virtual void call_input(EVENT * ev) = 0;
};

template<class EVENT>
class TaskRequirement_onEvent : public virtual BaseTaskRequirement {
public:

    virtual ~TaskRequirement_onEvent() {}

    virtual void call_requirement(EVENT * ev) = 0;
};

class TaskContainer : public virtual Base, public virtual Initializer {
public:
    typedef std::shared_ptr<TaskContainer> SPtr;

//    virtual ~TaskContainer() {
//        for (unsigned i=0;i<m_tasks.size();i++) {
//            m_tasks[i]->invalidate();
//        }
//    }

//    void uninstallTask(BaseLocalTask* t) {
//        for (int i=m_tasks.size()-1;i>=0;i--) {
//            if (m_tasks[i] == t) {
//                m_tasks.erase(m_tasks.cbegin()+i);

//                //rebuild exec id
//                //removing tasks perserve sorting.
//                //Therefore it's not necessary to resort tasks in links
//                for (unsigned j=0;j<m_tasks.size();j++) {
//                    m_tasks[i]->setExecId(j);
//                }

//                //uninstall task from links
//                t->invalidate();
//            }
//        }
//    }

    const std::vector<BaseLocalTask*> & getTasks() const { return m_tasks; }

    void register_task(BaseLocalTask *t) {
        t->setExecId(m_tasks.size());
        m_tasks.push_back(t);
    }

    void unregister_task(BaseLocalTask *t) {
        // std::cout << "delete_Params_callback" << std::endl;
        for (auto it = m_tasks.cbegin(); it != m_tasks.cend(); ++it) {
            if (*it == t) {
                m_tasks.erase(it);
                return;
            }
        }
    }

protected:
    std::vector<BaseLocalTask*> m_tasks;
};

class BaseSignal {
public:

    virtual const std::type_info & getTypeInfo() const = 0;

    virtual void add_requirement_on_event(BaseLocalTask* t) = 0;

    virtual void del_requirement_on_event(BaseLocalTask* t) = 0;


    virtual void add_task_on_event(BaseLocalTask* t) = 0;

    virtual void del_task_on_event(BaseLocalTask* t) = 0;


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
        for (auto it=m_tasks_requirements.cbegin();it!=m_tasks_requirements.cend();it++) {
            (*it)->call_requirement(ev);
        }

        //new we execute tasks
        //Warning !!! during execution of tasks
        //the following tasks may be uninstalled !
        auto it1=m_tasks_inputs.cbegin();
        while(it1 != m_tasks_inputs.cend()) {
            auto current = it1++;
            (*current)->call_input(ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
        }

        //Finally we run callbacks
        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
            it->second(ev);
        }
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
    }

    //For print debug
    void getInstalledRequirementsTasks(std::vector<BaseLocalTask*> & req) const override {
        for (auto it=m_tasks_requirements.cbegin();it!=m_tasks_requirements.cend();it++) {
            req.push_back(*it);
        }
    }

    void add_task_on_event(BaseLocalTask* t) override {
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
        }
    }

    void del_task_on_event(BaseLocalTask* t) override {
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

    inline size_t add_callback(std::function<void(EV*)> f) {
        size_t key = m_callbacks.size();
        while (m_callbacks.find(key) != m_callbacks.end()) key++;
        m_callbacks[key] = f;
        return key;
    }

    inline void del_callback(size_t key) {
        m_callbacks.erase(key);
    }

private:
    std::list<TaskRequirement_onEvent<EV>*> m_tasks_requirements;
    std::list<TaskInput_onEvent<EV>*> m_tasks_inputs;
    std::map<size_t,std::function<void(EV*)> > m_callbacks;
};



///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual DataTaskInstaller, public virtual InternalDataOwner {
    friend class BaseAllocator;
public:

    Signal<TaskEvent_Connection> signal_connection;
    Signal<TaskEvent_Disconnection> signal_disconnection;

    virtual bool canAddInput(BaseConnectable * ) = 0;

    virtual bool canAddOutput(BaseConnectable * ) = 0;

    virtual void addInput(BaseConnectable * ) = 0;

    virtual void addOutput(BaseConnectable * ) = 0;

    virtual void delInput(BaseConnectable * ) = 0;

    virtual void delOutput(BaseConnectable * ) = 0;

    virtual bool hasInput() const = 0;

    virtual bool hasOutput() const = 0;

    virtual const char * getName() const = 0;

    virtual const std::string getOwnerPath() const = 0;

    virtual const char * getHelp() const = 0;

    virtual const std::set<BaseConnectable *> & getInputs() const { return m_inputs; }

    virtual const std::set<BaseConnectable *> & getOutputs() const { return m_outputs; }

    virtual unsigned getNbEvent() const { return 0; }

    virtual Allocator * allocator() = 0;

protected:

    void clear_input_output() {
        auto inputs = m_inputs;
        auto outputs = m_outputs;

        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            delInput(*it);
            (*it)->delOutput(this);

            doDelInput(*it);
        }

        for (auto it=outputs.cbegin();it!=outputs.cend();it++) {
            delOutput(*it);
            (*it)->delInput(this);

            doDelOutput(*it);
        }

        m_outputs.clear();
        m_inputs.clear();
    }

    void doAddInput(BaseConnectable*c);

    void doAddOutput(BaseConnectable*c);

    void doDelInput(BaseConnectable*c);

    void doDelOutput(BaseConnectable*c);

private:
    std::set<BaseConnectable*> m_inputs;
    std::set<BaseConnectable*> m_outputs;
};


class ConnectableInputTask : public virtual BaseConnectable {
public:

    virtual ~ConnectableInputTask() {}

};


}
