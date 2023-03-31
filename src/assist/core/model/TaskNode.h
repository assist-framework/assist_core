#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/Params.h>
#include <assist/core/model/Links.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

class LocalTask;

class TaskPolicy {
public:
    typedef std::shared_ptr<TaskPolicy> SPtr;

    virtual void setup(LocalTask *) {}

    virtual bool canExecute(BaseDataLink* ) { return true; }
};

class LocalTask {
public:
    typedef std::shared_ptr<LocalTask> SPtr;

    LocalTask(std::string name,const std::list<BaseDataLink*> & in, std::function<void()> c)
    : m_name(name)
    , m_link_input(in)
    , m_callback(c) {
        m_policy = TaskPolicy::SPtr(new TaskPolicy());
        m_policy->setup(this);
    }

    template<class P,class... ARGS>
    void setPolicy(ARGS... args){
        m_policy = TaskPolicy::SPtr(new P(args...));
        m_policy->setup(this);
    }

    void notify_link(BaseDataLink* l) {
        if (! m_policy->canExecute(l)) return;

        helper::AdvancedTimer::stepBegin(m_name);
        m_callback();
        helper::AdvancedTimer::stepEnd(m_name);
    }

    const std::list<BaseDataLink*> & getInputs() const { return m_link_input; }

private:
    std::string m_name;
    std::list<BaseDataLink*> m_link_input;
    std::function<void()> m_callback;
    TaskPolicy::SPtr m_policy;
};

class TaskNode : public BaseNode {
private:
    std::set<BaseDataLinkIn*> m_links_input;
    std::set<BaseDataLinkOut*> m_links_output;
    std::set<BaseDataLinkInOut*> m_links_inoutput;

public:


    class InternalStreamOut {
    public:
        InternalStreamOut(TaskNode * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (m_object->d_printLog.getValue()) std::cout << str;
            m_object->stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        TaskNode * m_object;
        bool m_empty;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(TaskNode * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamErr & operator<<(const T & str) {
            std::cerr << str;
            m_object->stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        TaskNode * m_object;
        bool m_empty;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(TaskNode * owner) : m_object(owner) {}

        friend void operator<<(InternalStreamOut & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            if (endl.m_object->d_printLog.getValue()) std::cout << std::endl;
        }

        friend void operator<<(InternalStreamErr & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            std::cerr << std::endl;
        }

        const std::string getLog() const {
            return m_object->stream.str();
        }

        void writeEndline() const {
            m_object->stream << std::endl;
        }

        void clear() const {
            m_object->stream = std::stringstream();
        }

        unsigned size() const {
            return m_object->stream.str().length();
        }

    private:
        TaskNode * m_object;
    };

    Params<std::string> d_name;
    Params<bool> d_printLog;


    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    TaskNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, true, "printLog", "Print the log of the component on terminal"))
    , sout(this)
    , serr(this)
    , sendl(this)
    {}

    virtual ~TaskNode() {}

    void setName(const std::string & name) override {
        d_name.setValue(name);
    }

    std::string getName() const override {
        return d_name.getValue();
    }

	virtual void init() {} //Called after the scene is completely loaded (before the view)

    InternalDataContainer & internalData() override { return m_internalData; }

    //When a link is modified this function is called
    void notify_link(BaseDataLink * l = NULL) {
        auto it_task = m_execute_map.find(l);
        if (it_task == m_execute_map.cend()) return; //no task on this link

        for (auto it = it_task->second.cbegin(); it!= it_task->second.cend(); it++) {
            (*it)->notify_link(l); // try to execute the task if policy is ok
        }
    }

    inline typename BaseDataLink::InitLink initLink(BaseDataLink * /*l*/, const char * name, const char * help) {
        return typename BaseDataLink::InitLink(name,help,this);
    }

    const std::set<BaseDataLinkIn*> & getInputLinks() const { return m_links_input; }

    const std::set<BaseDataLinkOut*> & getOutputLinks() const { return m_links_output; }

    const std::set<BaseDataLinkInOut*> & getInOutputLinks() const { return m_links_inoutput; }

    void registerInputLink(BaseDataLinkIn * l) { m_links_input.insert(l); }

    void unregisterInputLink(BaseDataLinkIn * l) { m_links_input.erase(l); }

    void registerOutputLink(BaseDataLinkOut * l) { m_links_output.insert(l); }

    void unregisterOutputLink(BaseDataLinkOut * l) { m_links_output.erase(l); }

    void registerInOutputLink(BaseDataLinkInOut * l) { m_links_inoutput.insert(l); }

    void unregisterInOutputLink(BaseDataLinkInOut * l) { m_links_inoutput.erase(l); }

    LocalTask & installTask(const std::list<BaseDataLink*> & in, std::function<void()> f, const std::string & sub_name = "") {
        std::string task_name = this->getClassName();
        if (! sub_name.empty()) task_name += "::" + sub_name;

        LocalTask * t = new LocalTask(task_name, in, f); //it is put in a shared point no delete
        LocalTask::SPtr sptr(t);
        m_tasks.push_back(sptr);

        for (auto it = in.begin(); it != in.end(); ++it) {
            m_execute_map[*it].insert(sptr);
        }

        return *t;
    }

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    std::vector<LocalTask::SPtr> m_tasks;
    std::map<BaseDataLink*, std::set<LocalTask::SPtr> > m_execute_map;
};

}
