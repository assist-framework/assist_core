#pragma once

#include <set>
#include <map>
#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/InternalData.h>

namespace assist::core {

class TaskRequirements;
class TaskInputs;

class BaseSignalOut : public virtual BaseConnectable {
    friend class SignalHandler;
public:

    BaseSignalOut(const InitSignalOut & init)
    : m_internalData(this)
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help) {}

    bool canAddInput(BaseConnectable *) override { return false; }

    bool canAddOutput(BaseConnectable *) override { return false; }

    void addInput(BaseConnectable * ) override {}

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * ) override {}

    void delOutput(BaseConnectable * ) override {}

    bool hasInput() const override { return false; }

    bool hasOutput() const override { return false; }

    typedef std::shared_ptr<BaseSignalOut> SPtr;
    typedef std::weak_ptr<BaseSignalOut> WPtr;

    void add_task_on_event(const std::type_info & event_type, BaseConnectable * node,LocalTask* t) override;

    void del_task_on_event(const std::type_info & event_type, BaseConnectable * i,LocalTask* t) override;

    virtual bool acceptEventType(const std::type_info & event_type) = 0;

    const std::map<BaseConnectable*, std::vector<BaseLocalTask*> > & getExecMap() { return m_tasks_exec; }

    const char * getName() const override  { return m_name; }

    InternalDataContainer & internalData() override { return m_internalData; }

    //For print debug
    virtual std::set<TaskRequirements*> getRequirements() = 0;

    //For print debug
    virtual std::set<TaskInputs*> getTaskInputs() = 0;

    BaseSignalHandler * getOwner() { return m_owner; }

    const char * getHelp() const override { return m_help; }

    unsigned getNbEvent(BaseConnectable * c) const override {
        unsigned res = 0;

        auto it = m_tasks_exec.find(c);
        if (it != m_tasks_exec.cend()) {
            for (unsigned i=0;i<it->second.size();i++) {
                res += it->second[i]->getNbExec();
            }
        }

        return res;
    }

    const std::string getOwnerPath() const override {
        return m_owner->getPath();
    }

protected:
    std::map<BaseConnectable*, std::vector<BaseLocalTask*> > m_tasks_exec;
    InternalDataContainer m_internalData;
    BaseSignalHandler * m_owner;
    const char * m_name;
    const char * m_help;
};

class BaseSignalIn : public virtual BaseConnectable {
public:

    BaseSignalIn(const InitSignalIn & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner)
    , m_internalData(this) {}

    typedef std::shared_ptr<BaseSignalIn> SPtr;
    typedef std::weak_ptr<BaseSignalIn> WPtr;

    const std::vector<BaseConnectable*> & getLinked() const { return m_connectedLinks; }

    bool hasInput(BaseConnectable * l) {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    void add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override;

    void del_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override;

    bool hasInput() const override { return m_connectedLinks.size(); }

    bool hasOutput() const override { return false; }

    bool canAddInput(BaseConnectable * l) override;

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addInput(BaseConnectable * l) override;

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * l) override;

    void delOutput(BaseConnectable * ) override {}

    inline InternalDataContainer & internalData() override { return m_internalData; }

    const char * getType() { return "signal"; }

    unsigned size() { return m_connectedLinks.size(); }

    const char * getName() const override { return m_name; }

    BaseLinkContainer * getOwner() { return m_owner; }

    const char * getHelp() const override { return m_help; }

    void setLinkOwner(BaseLinkContainer * o) { m_owner = o; }

    const std::string getOwnerPath() const override {
        return m_owner->getPath();
    }

protected:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;
    InternalDataContainer m_internalData;
    std::vector<BaseConnectable*> m_connectedLinks;

};



/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
template<class T>
class SignalIn : public BaseSignalIn {
public:

    SignalIn(const InitSignalIn & init)
    : BaseSignalIn(init)
    , m_allocator(BaseAllocator::create_SignalIn(init.m_owner,this)) {}

    const std::vector<BaseConnectable*> & getLinked() const { return m_connectedLinks; }

    bool isConnected(BaseConnectable * l) {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    inline InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info& getTypeInfo() const override { return typeid(T); }

    unsigned size() { return m_connectedLinks.size(); }

private:
    BaseAllocator::UPtr m_allocator;

    const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
};

template<class T>
class SignalOut : public BaseSignalOut {
public:

    SignalOut(const InitSignalOut & init)
    : BaseSignalOut(init)
    , m_allocator(BaseAllocator::create_SignalOut(init.m_owner,this)) {}

    const std::type_info& getTypeInfo() const override { return typeid(T); }

    void listen_start(TaskRequirements * req, std::function<bool(T*)> f) {
        m_signal_requirements[req] = f;
    }

    void listen_stop(TaskRequirements * req) {
        m_signal_requirements.erase(req);
    }

    void listen_start(TaskInputs * req, std::function<void(T*)> f) {
        m_signal_inputs[req] = f;
    }

    void listen_stop(TaskInputs * req) {
        m_signal_inputs.erase(req);
    }

    inline void notify_event() const {
        T ev;
        do_notify_event(&ev);
    }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        T ev(args...);
        do_notify_event(&ev);
    }

    inline void do_notify_event(T * ev) const {
        //execute requirements update
        if (m_signal_requirements.size()) {
            std::set<BaseLocalTask*> tasks;
            for (auto it=m_signal_requirements.cbegin();it!=m_signal_requirements.cend();it++) {
                if (it->second(ev) == true) { //if requirement need update validity
                    tasks.insert(it->first->getTask().get());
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
                auto & task_to_execute = (*current).second;

                for (unsigned tid=0;tid<task_to_execute.size();tid++) {
                    BaseLocalTask* task = task_to_execute[tid];
//                    if (task->acceptEvent(&ev))
                        task->execute(ev); //fast call no check of accept before task (since the pin should only have tasks accepting the event)
                }
            }
        }
    }

    bool acceptEventType(const std::type_info & event_type) override {
        return event_type == typeid(T);
    }

    //For print debug
    std::set<TaskRequirements*> getRequirements() override {
        std::set<TaskRequirements*> res;
        for (auto it=m_signal_requirements.cbegin();it!=m_signal_requirements.cend();it++) {
            res.insert(it->first);
        }
        return res;
    }

    //For print debug
    std::set<TaskInputs*> getTaskInputs() override {
        std::set<TaskInputs*> res;
        for (auto it=m_signal_inputs.cbegin();it!=m_signal_inputs.cend();it++) {
            res.insert(it->first);
        }
        return res;
    }

private:
    BaseAllocator::UPtr m_allocator;
    std::map<TaskRequirements*,std::function<bool(T *)>> m_signal_requirements;
    std::map<TaskInputs*,std::function<void(T *)>> m_signal_inputs;

    const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
};

}

namespace assist {

template<class T>
using SignalIn=core::SignalIn<T>;

template<class T>
using SignalOut=core::SignalOut<T>;

}
