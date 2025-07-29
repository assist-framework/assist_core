#pragma once

#include <cmath>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/Cast.h>
#include <assist/core/model/Allocator.h>
#include <assist/core/model/TaskEvent.h>
#include <vector>
#include <memory>

namespace assist::core {

class Base {
public:
    typedef std::shared_ptr<Base> SPtr;
    typedef std::weak_ptr<Base> WPtr;

    virtual const std::type_info& getTypeInfo() const = 0;

    Base * toBase() { return this; }

};

class Initializer {
public:

    struct InitFromNodeDefault {
        Initializer * owner;
        const char* name;
        const char* help;

        template<class T>
        inline operator InitParamsDefault<T>() const {
            return InitParamsDefault<T>(name,help,(ParamsContainer*) owner);
        }

        inline operator BaseInitLink() const {
            return BaseInitLink(name,help,(BaseLinkContainer*) owner);
        }

        template<class T>
        inline operator InitDataOutDefault<T>() const {
            return InitDataOutDefault<T>(name,help,(BaseLinkContainer*) owner);
        }
    };

    template<class T>
    struct InitFromNodeValue {
        const T & value;
        Initializer * owner;
        const char* name;
        const char* help;

        inline operator InitParamsValue<T>() const {
            return InitParamsValue<T>(value,name,help,(ParamsContainer*) owner);
        }

        inline operator InitDataOutValue<T>() const {
            return InitDataOutValue<T>(value,name,help,(BaseLinkContainer*) owner);
        }

        inline operator InitLinkValue<T>() const {
            return InitLinkValue<T>(value,name,help,(BaseLinkContainer*) owner);
        }
    };

    template<typename OWNER>
    struct InitTaskFromNode {
        Initializer * owner;
        void (OWNER::*method)(core::TaskEvent *);
        const char* name;
        const char* help;

        operator BaseInitTask() const {
            return BaseInitTask(name, help, std::bind(method, (OWNER*) owner, std::placeholders::_1), (OWNER*) owner);
        }
    };

    inline InitFromNodeDefault _init(const char* name, const char* help) {
        return InitFromNodeDefault{this, name, help};
    }

    template<class T>
    inline InitFromNodeValue<T> _init(const T & v,const char* name, const char* help) {
        return InitFromNodeValue<T>{v, this, name, help};
    }

    template<typename OWNER>
    inline InitTaskFromNode<OWNER> _init(void (OWNER::*method)(core::TaskEvent* ), const char* name, const char* help) {
        return InitTaskFromNode<OWNER>{this, method, name, help};
    }
};

class InternalDataOwner : public virtual Base {
public:
    typedef std::shared_ptr<InternalDataOwner> SPtr;
    typedef std::weak_ptr<InternalDataOwner> WPtr;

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

        ConectableContainerVec(std::vector<std::shared_ptr<T> > & vec)
        : m_data(vec)
        , m_id(0) {}

        BaseConnectable * get() override { return m_data[m_id].get(); }

        bool end() override { return m_id>=m_data.size(); }

        void next() { m_id++; }

    private:
        std::vector<std::shared_ptr<T> > & m_data;
        unsigned m_id;
    };

    template<class T>
    class ConectableContainerSet : public BaseConectableContainer {
    public:

        ConectableContainerSet(std::set<std::shared_ptr<T> > & vec)
        : m_data(vec) {
            m_it = m_data.cbegin();
        }

        BaseConnectable * get() override { return (*m_it).get(); }

        bool end() override { return m_it == m_data.cend(); }

        void next() override { m_it++; }

    private:
        typename std::set<std::shared_ptr<T> > & m_data;
        typename std::set<std::shared_ptr<T> >::const_iterator m_it;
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
    static BaseConectableContainer::SPtr create_container(std::set<std::shared_ptr<T> > & vec) {
        return BaseConectableContainer::SPtr(new ConectableContainerSet<T>(vec));
    }

    template<class T>
    static BaseConectableContainer::SPtr create_container(std::vector<std::shared_ptr<T> > & vec) {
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

class BaseLinkContainer : public virtual NamedObject {
    friend class BaseDataContainer;
    friend class BaseAllocator;
protected:
    std::vector<std::shared_ptr<BaseDataOut> > m_data_out;
    std::vector<std::shared_ptr<BaseDataLinkIn> > m_links_input;
    std::vector<std::shared_ptr<BaseDataLinkOut> > m_links_output;
    std::vector<std::shared_ptr<BaseDataLinkInOut> > m_links_inoutput;
    std::vector<std::shared_ptr<BaseDataListInput> > m_links_listinput;
    std::vector<std::shared_ptr<BaseSignalIn> > m_links_signal_in;
    std::vector<std::shared_ptr<BaseSignalOut>> m_signals_out;

public:

    virtual const char * getName() const = 0;

    virtual const std::string getPath() const = 0;

    const std::vector<std::shared_ptr<BaseDataOut>> & getDataOuts() const { return m_data_out; }

    const std::vector<std::shared_ptr<BaseDataLinkIn>> & getInputLinks() const { return m_links_input; }

    const std::vector<std::shared_ptr<BaseDataLinkOut>> & getOutputLinks() const { return m_links_output; }

    const std::vector<std::shared_ptr<BaseDataLinkInOut>> & getInOutputLinks() const { return m_links_inoutput; }

    const std::vector<std::shared_ptr<BaseSignalIn>> & getInputSignals() const { return m_links_signal_in; }

    const std::vector<std::shared_ptr<BaseDataListInput>> & getDataListInputs() const { return m_links_listinput; }

    const std::vector<std::shared_ptr<BaseSignalOut>> & getOutputSignals() const { return m_signals_out; }

    ConnectableIterator::SPtr getConnectableIterator();

    inline BaseInitLink initSignal(BaseSignalIn * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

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
    inline void add_task_on_event(LocalTask* t) { add_task_on_event(typeid(EVENT),t); }

    template<class EVENT>
    inline void del_task_on_event(LocalTask* t) { del_task_on_event(typeid(EVENT),t); }

    virtual void add_task_on_event(const std::type_info & info, LocalTask* t) = 0;

    virtual void del_task_on_event(const std::type_info & info, LocalTask* t) = 0;

};

class BaseLocalTask : public virtual NamedObject {
public:
    virtual void updateValidity() = 0;

    virtual void execute(TaskEvent * ev) = 0;

    virtual unsigned getExecId() const = 0;

    virtual unsigned long getNbExec() const = 0;
};

class BaseSignal {
public:
    //For print debug
    virtual std::set<TaskRequirements*> getRequirements() = 0;

    //For print debug
    virtual std::set<TaskInputs*> getTaskInputs() = 0;

    virtual unsigned getNbEvent() const = 0;

    virtual const std::type_info & getType() const = 0;

    virtual const std::vector<BaseLocalTask*> & getExecMap() const = 0;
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

    inline void listen_start(TaskInputs * req, std::function<void(EV *)> f) {
        m_signal_inputs[req] = f;
    }

    inline void listen_stop(TaskInputs * req) {
        m_signal_inputs.erase(req);
    }

    template<class... ARGS>
    inline void notify(ARGS... args) const {
        EV ev(args...);
        do_notify_event(&ev);
    }

    inline void do_notify_event(EV * ev) const {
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

        //now we notify inputs
        for (auto it=m_signal_inputs.cbegin();it!=m_signal_inputs.cend();it++) {
            it->second(ev);
        }

        //new we execute tasks
        if (m_tasks_exec.size()) {//TASKS
            //Warning !!! during execution of tasks
            //the following tasks may be uninstalled !
            auto it1=m_tasks_exec.cbegin();
            while(it1 != m_tasks_exec.cend()) {
                auto current = it1++;
                auto & task_to_execute = (*current);
                task_to_execute->execute(ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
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

    //For print debug
    inline std::set<TaskInputs*> getTaskInputs() override {
        std::set<TaskInputs*> res;
        for (auto it=m_signal_inputs.cbegin();it!=m_signal_inputs.cend();it++) {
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

    const std::type_info & getType() const override { return typeid(EV); }

    inline const std::vector<BaseLocalTask*> & getExecMap() const override { return m_tasks_exec; }

    inline void add_task_on_event(BaseLocalTask* t) {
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

    inline void del_task_on_event(BaseLocalTask* t) {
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
    std::map<TaskInputs*,std::function<void(EV*)>> m_signal_inputs;
    std::vector<BaseLocalTask*> m_tasks_exec;
    std::map<size_t,std::function<void(EV*)> > m_callbacks;
};

///Shared interface betwwen data / Params / datalinks / signals
class BaseConnectable : public virtual Base, public virtual DataTaskInstaller, public virtual InternalDataOwner, public virtual DeleteNotifyer {
    friend class BaseAllocator;

public:

    typedef std::shared_ptr<BaseConnectable> SPtr;
    typedef std::weak_ptr<BaseConnectable> WPtr;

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

protected:

    void clear_input_output() {
        auto inputs = m_inputs;
        m_inputs.clear();
        for (auto it=inputs.cbegin();it!=inputs.cend();it++) {
            delInput(*it);
            (*it)->delOutput(this);
            // (*it)->doDelOutput(this);
        }

        auto outputs = m_outputs;
        m_outputs.clear();

        for (auto it=outputs.cbegin();it!=outputs.cend();it++) {
            delOutput(*it);
            (*it)->delInput(this);
            // (*it)->doDelInput(this);
        }
    }

    void doAddInput(BaseConnectable*c) {
        m_inputs.insert(c);
        c->m_outputs.insert(this);
    }

    void doAddOutput(BaseConnectable*c) {
        m_outputs.insert(c);
        c->m_inputs.insert(this);
    }

    void doDelInput(BaseConnectable*c) {
        m_inputs.erase(c);
        c->m_outputs.erase(this);
    }

    void doDelOutput(BaseConnectable*c) {
        m_outputs.erase(c);
        c->m_inputs.erase(this);
    }

private:
    std::set<BaseConnectable*> m_inputs;
    std::set<BaseConnectable*> m_outputs;
};


class ConnectableInputTask : public virtual BaseConnectable {
public:

    virtual ~ConnectableInputTask() {}

};





}
