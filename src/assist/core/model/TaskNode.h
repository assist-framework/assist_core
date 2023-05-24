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
#include <unordered_set>

#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core {

class TaskNode : public BaseNode, public virtual BaseLinkContainer {
private:
    std::set<BaseDataLinkIn*> m_links_input;
    std::set<BaseDataLinkOut*> m_links_output;
    std::set<BaseDataLinkInOut*> m_links_inoutput;
    std::set<BaseDataLinkContainer*> m_data_output;
    std::set<BaseDataListInput *> m_links_listinput;

    std::set<Signal*>  m_links_signal;

public:

    class LocalTask {
        friend class TaskNode;
    public:
    //    typedef std::shared_ptr<LocalTask> SPtr;
        class SPtr : public std::shared_ptr<LocalTask> {
        public:

            class TaskPolicy {
            public:
                virtual void setup(SPtr ) {}

                virtual bool canExecute(BaseLinkContainer::Task_Event , BaseLink* ) { return true; }
            };

            SPtr() : std::shared_ptr<LocalTask>() {}

            SPtr(LocalTask * t) : std::shared_ptr<LocalTask>(t) {}

            const std::string & getName() const
            {
                return get()->m_sub_task_name;
            }

            template<class P,class... ARGS>
            SPtr & addPolicy(ARGS... args){
                return addPolicy(std::shared_ptr<TaskPolicy>(new P(args...)));
            }

            template<class P>
            SPtr & addPolicy(){
                return addPolicy(std::shared_ptr<TaskPolicy>(new P()));
            }

            template<class P>
            SPtr & addPolicy(const std::list<BaseLink*> & list){
                return addPolicy(std::shared_ptr<TaskPolicy>(new P(list)));
            }

            SPtr & addPolicy(std::shared_ptr<TaskPolicy> sptr){
                get()->m_policy.push_back(sptr);
                sptr->setup(*this);//this is to add new dependencies in the task
                return *this;
            }

            void registerInput(BaseLink * l) {
                get()->m_owner->registerTaskLink(l,*this);
            }

            void unregisterInput(BaseLink * l) {
                get()->m_owner->unregisterTaskLink(l,*this);
            }

            void execute() {
                get()->notify_link(BaseLinkContainer::Task_Event::DEFAULT, NULL);
            }
        };

        LocalTask(TaskNode * tn, std::string name, std::function<void()> c)
        : m_owner(tn)
        , m_sub_task_name(name)
        , m_callback(c) {}

        const std::set<BaseLink*> & getInputs() const {
            return m_link_input;
        }

        void notify_link(BaseLinkContainer::Task_Event e, BaseLink* l = NULL) {
            for (unsigned i=0;i<m_policy.size();i++) {
                if (! m_policy[i]->canExecute(e, l)) {
                    return; // the policy is not ok !
                }
            }

            std::string task_name = m_owner->getName();
            if (! m_sub_task_name.empty()) task_name += "::" + m_sub_task_name;

            helper::AdvancedTimer::stepBegin(task_name);
            m_callback();
            helper::AdvancedTimer::stepEnd(task_name);
        }

//        const std::set<BaseLink*> & getInputs() const {
//            return m_link_input;
//        }

//        inline void removeInput(BaseLink* l) {
//            m_link_input.erase(l);
//        }

        TaskNode * getNode() { return m_owner;}

    private:
        TaskNode * m_owner;
        std::string m_sub_task_name;
        std::set<BaseLink*> m_link_input;
        std::function<void()> m_callback;
        std::vector<std::shared_ptr<SPtr::TaskPolicy> > m_policy;
    };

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
    , d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
    , sout(this)
    , serr(this)
    , sendl(this)
    , m_internalData(this)
    {}

    virtual ~TaskNode() {}

    void setName(const std::string & name) override { d_name.setValue(name); }

    const std::string & getName() const override { return d_name.getValue(); }

	virtual void init() {} //Called after the scene is completely loaded (before the view)

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    //When a link is modified this function is called
    void notify_link(BaseLinkContainer::Task_Event e, BaseLink * l = NULL) override {
        auto it_task = m_execute_map.find(l);
        if (it_task == m_execute_map.cend()) return; //no task on this link

//        std::cout << "I HAVE call link " << l->getName() << " : with " << it_task->second.size() << "tasks" << std::endl;

        for (auto it = it_task->second.cbegin(); it!= it_task->second.cend(); it++) {
            LocalTask::SPtr t = *it;
            t->notify_link(e, l); // try to execute the task if policy is ok
        }
    }

    inline typename BaseLink::InitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
        return typename BaseLink::InitLink(name,help,this);
    }

    template<class T>
    inline typename DataOut<T>::InitData initData(DataOut<T> * , const T v, const char * name, const char * help) {
        return typename DataOut<T>::InitData(v,name,help,this);
    }

    template<class T>
    inline typename BaseLink::InitLink initData(DataOut<T> * , const char * name, const char * help) {
        return typename BaseLink::InitLink(name,help,this);
    }

    const std::set<BaseDataLinkIn*> & getInputLinks() const { return m_links_input; }

    const std::set<BaseDataLinkOut*> & getOutputLinks() const { return m_links_output; }

    const std::set<BaseDataLinkInOut*> & getInOutputLinks() const { return m_links_inoutput; }

    const std::set<BaseDataLinkContainer*> & getOutputData() const { return m_data_output; }

    const std::set<Signal*> & getSignal() const { return m_links_signal; }

    const std::set<BaseDataListInput*> & getDataListInput() const { return m_links_listinput; }

    void registerInputLink(BaseDataLinkIn * l) override { m_links_input.insert(l); }

    void registerOutputLink(BaseDataLinkOut * l) override { m_links_output.insert(l); }

    void registerOutputData(BaseDataLinkContainer * l) override { m_data_output.insert(l); }

    void registerInOutputLink(BaseDataLinkInOut * l) override { m_links_inoutput.insert(l); }

    void registerSignal(Signal* l) override { m_links_signal.insert(l); }

    void registerListInput(BaseDataListInput * l) override { m_links_listinput.insert(l); }

    void unregisterInputLink(BaseDataLinkIn * l) override {
        clearLinkFromTasks(l);
        m_links_input.erase(l);
    }

    void unregisterOutputLink(BaseDataLinkOut * l) override {
        clearLinkFromTasks(l);
        m_links_output.erase(l);
    }

    void unregisterInOutputLink(BaseDataLinkInOut * l) override {
        clearLinkFromTasks(l);
        m_links_inoutput.erase(l);
    }

    void unregisterOutputData(BaseDataLinkContainer * l) override {
        m_data_output.erase(l);
    }

    void unregisterSignal(Signal * l) override {
        clearLinkFromTasks(l);
        m_links_signal.erase(l);
	}

    void unregisterListInput(BaseDataListInput * l) override {
        clearLinkFromTasks(l);
        m_links_listinput.erase(l);
    }

	LocalTask::SPtr installTask(const std::list<BaseLink*> & in, std::function<void()> f, const std::string & sub_name = "") {
        LocalTask * t = new LocalTask(this, sub_name, f); //it is put in a shared point no delete
        LocalTask::SPtr sptr(t);

        for (auto it = in.begin(); it != in.end(); ++it) {
            sptr.registerInput(*it);
        }

        return sptr;
    }

    void uninstallTask(LocalTask::SPtr t) {
        for (auto it=m_execute_map.begin();it!=m_execute_map.end();it++) {
            erase_task(t,it->second);
        }
    }

    const std::map<BaseLink*, std::vector<LocalTask::SPtr> >& getExecuteMap() const {
		return m_execute_map;
	}

    const std::vector<LocalTask::SPtr> * getRegisteredTask( BaseLink * link) const {
        std::map<BaseLink*, std::vector<LocalTask::SPtr> >::const_iterator it;
        if((it = m_execute_map.find(link)) != m_execute_map.cend() )
            return &(it->second);
        else
            return NULL;
	}

    template<class R>
    static inline std::string decodeClassName() {
        return helper::NameDecoder::decodeClassName(typeid(R));
    }

    template<class R>
    static inline std::string decodeNamespaceName() {
        return helper::NameDecoder::decodeNamespaceName(typeid(R));
    }

    template<class R>
    static inline std::string decodeTemplateName() {
        return helper::NameDecoder::decodeTemplateName(typeid(R));
    }

    size_t getId() const override { return BaseNode::getId();}

    const std::type_info& getTypeInfo() const {
        return typeid(*this);
    }

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    std::map<BaseLink*, std::vector<LocalTask::SPtr> > m_execute_map;

    void registerTaskLink(BaseLink* l, LocalTask::SPtr task) {
        push_task(task,m_execute_map[l]);
        task->m_link_input.insert(l);
    }

    void unregisterTaskLink(BaseLink* l, LocalTask::SPtr task) {
        task->m_link_input.erase(l);

        auto it_link=m_execute_map.find(l);
        if (it_link == m_execute_map.cend()) return;

        erase_task(task, it_link->second);
        if (it_link->second.empty()) m_execute_map.erase(it_link);
    }

    void clearLinkFromTasks(BaseLink* l) {
        auto it_link = m_execute_map.find(l);
        if (it_link==m_execute_map.end()) return;

        std::vector<LocalTask::SPtr> & tasks = it_link->second;
        for (auto it=tasks.begin();it!=tasks.end();it++) {
            (*it)->m_link_input.erase(l);
        }
    }

private:
    inline void erase_task(LocalTask::SPtr t, std::vector<LocalTask::SPtr> & tasks) {
        for (int i=tasks.size()-1;i>=0;i--) {
            if (tasks[i] == t) {
                tasks.erase(tasks.cbegin()+i);
            }
        }
    }


    inline void push_task(LocalTask::SPtr t, std::vector<LocalTask::SPtr> & tasks) {
        for (unsigned i=0;i<tasks.size();i++) {
            if (tasks[i] == t) return; // task is already in the list
        }
        tasks.push_back(t);
    }

};


}
