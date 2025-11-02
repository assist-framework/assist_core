#pragma once

#include <cmath>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>
#include <assist/core/model/Allocator.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <vector>
#include <memory>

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

    template<class EVENT>
    inline void add_task_on_event(BaseLocalTask* t) { add_task_on_event(typeid(EVENT),t); }

    template<class EVENT>
    inline void del_task_on_event(BaseLocalTask* t) { del_task_on_event(typeid(EVENT),t); }

    virtual void add_task_on_event(const std::type_info & info, BaseLocalTask* t) = 0;

    virtual void del_task_on_event(const std::type_info & info, BaseLocalTask* t) = 0;

};

class BaseLocalTask : public InternalDataOwner, public virtual NamedObject {
public:
    virtual void updateValidity() = 0;

    // virtual void execute(TaskEvent * ev) = 0;

    virtual const char * getHelp() const = 0;

    virtual unsigned getExecId() const = 0;

    virtual unsigned long getNbExec() const = 0;

    virtual void invalidate() = 0;

    virtual void setExecId(unsigned i) = 0;

    virtual unsigned long getNumberOfExecution() const = 0;

    virtual bool isValid() = 0;

    virtual const std::vector<std::shared_ptr<TaskRequirements> > & getRequirements()  = 0;
};

class TaskContainer : public virtual Base, public virtual Initializer {
public:
    typedef std::shared_ptr<TaskContainer> SPtr;

    virtual ~TaskContainer() {
        for (unsigned i=0;i<m_tasks.size();i++) {
            m_tasks[i]->invalidate();
        }
    }

    void uninstallTask(BaseLocalTask* t) {
        for (int i=m_tasks.size()-1;i>=0;i--) {
            if (m_tasks[i] == t) {
                m_tasks.erase(m_tasks.cbegin()+i);

                //rebuild exec id
                //removing tasks perserve sorting.
                //Therefore it's not necessary to resort tasks in links
                for (unsigned j=0;j<m_tasks.size();j++) {
                    m_tasks[i]->setExecId(j);
                }

                //uninstall task from links
                t->invalidate();
            }
        }
    }

    const std::vector<BaseLocalTask*> & getTasks() const { return m_tasks; }

    void register_task(BaseLocalTask *t) {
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
    //For print debug
    virtual std::set<TaskRequirements*> getRequirements() = 0;

    virtual unsigned getNbEvent() const = 0;

    virtual const std::type_info & getTypeInfo() const = 0;

    virtual const std::vector<BaseLocalTask*> & getExecMap() const = 0;

    virtual void do_add_task_on_event(BaseLocalTask* t) = 0;

    virtual void do_del_task_on_event(BaseLocalTask* t) = 0;

};

template<class EV>
class Signal : public BaseSignal {
public:

    inline void listen_start(TaskRequirements * req, std::function<bool(EV *)> f) {
        m_signal_requirements[req] = f;
    }

    inline void listen_stop(TaskRequirements * req) {
        m_signal_requirements.erase(req);
    }

#ifdef NOINPUT
    inline void listen_start(TaskInputs * req, std::function<void(EV *)> f) {
        m_signal_inputs[req] = f;
    }

    inline void listen_stop(TaskInputs * req) {
        m_signal_inputs.erase(req);
    }
#endif
    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        EV ev(args...);
        notify(&ev);
    }

    inline void notify(EV * ev) const {
        //execute requirements update
        if (m_signal_requirements.size()) {
            std::set<BaseLocalTask*> tasks;
            for (auto it=m_signal_requirements.cbegin();it!=m_signal_requirements.cend();it++) {
                if (it->second(ev) == true) { //if requirement need update validity
                    tasks.insert(it->first->getTask());
                }
            }

            //now we test the validity of tasks whth a requirement changed
            for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
                (*it)->updateValidity();
            }
        }
#ifdef NOINPUT
        //now we notify inputs
        for (auto it=m_signal_inputs.cbegin();it!=m_signal_inputs.cend();it++) {
            it->second(ev);
        }
#endif
        //new we execute tasks
        if (m_tasks_exec.size()) {//TASKS
            //Warning !!! during execution of tasks
            //the following tasks may be uninstalled !
            auto it1=m_tasks_exec.cbegin();
            while(it1 != m_tasks_exec.cend()) {
                auto current = it1++;
                auto & task_to_execute = (*current);
#ifdef NOINPUT
                task_to_execute->execute(ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
#endif
            }
        }

        //Finally we run callbacks
        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
            it->second(ev);
        }
    }

    //For print debug
    inline std::set<TaskRequirements*> getRequirements() override {
        std::set<TaskRequirements*> res;
        for (auto it=m_signal_requirements.cbegin();it!=m_signal_requirements.cend();it++) {
            res.insert(it->first);
        }
        return res;
    }

    inline unsigned getNbEvent() const override {
        unsigned res = 0;

        for (unsigned i=0;i<m_tasks_exec.size();i++) {
            res += m_tasks_exec[i]->getNbExec();
        }

        return res;
    }

    const std::type_info & getTypeInfo() const override { return typeid(EV); }

    inline const std::vector<BaseLocalTask*> & getExecMap() const override { return m_tasks_exec; }

    void do_add_task_on_event(BaseLocalTask* t) override {
        // if (event_type != typeid(TaskEvent_Any)) {
        //     if (! acceptEventType(event_type)) {
        //         std::cerr << "Cannot add signal " << core::helper::NameDecoder::decodeFullName(event_type) << " on signal " <<
        //             (std::string(getOwner()->getName()) + ":" + this->getName() + ":"+ core::helper::NameDecoder::decodeFullName(getTypeInfo())) <<
        //             " for task " << t->getName() << std::endl;
        //         return;
        //     }
        // }

        auto & installed_tasks = m_tasks_exec;

        //test if the tasks already exist
        for (unsigned i=0;i<installed_tasks.size();i++) {
            if (installed_tasks[i]==t) return;
        }

        //add the task in the correct order
        unsigned pos_id = 0;
        //search for the if where to put the task
        while (pos_id<installed_tasks.size()) {
            if (installed_tasks[pos_id]->getExecId() > t->getExecId())
                break;
            pos_id++;
        }

        //reserve space for task
        installed_tasks.push_back(NULL);

        //shift all tasks right in the vector
        //note that this loop is not executed if the task is the last one
        for (unsigned i=installed_tasks.size()-1;i>pos_id;i--) {
            installed_tasks[i]=installed_tasks[i-1];
        }

        //add the task at the correct location
        installed_tasks[pos_id] = t;
    }

    void do_del_task_on_event(BaseLocalTask* t) override {
        // if (event_type != typeid(TaskEvent_Any)) {
        //     if (! acceptEventType(event_type)) {
        //         std::cerr << "Cannot del signal " << core::helper::NameDecoder::decodeFullName(event_type) << " on signal " <<
        //             core::helper::NameDecoder::decodeFullName(getTypeInfo()) << std::endl;
        //         return;
        //     }
        // }

        std::vector<BaseLocalTask*> & installed_tasks = m_tasks_exec;

        //remove the task sptr
        for (int i=installed_tasks.size()-1;i>=0;i--) {
            if (installed_tasks[i] == t) {
                installed_tasks.erase(installed_tasks.cbegin()+i);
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
    std::map<TaskRequirements*,std::function<bool(EV*)>> m_signal_requirements;
    std::vector<BaseLocalTask*> m_tasks_exec;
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
