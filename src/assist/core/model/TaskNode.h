#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>
#include <unordered_set>

#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/LocalTask.h>

namespace assist::core {

class TaskNode : public BaseNode, public virtual BaseLinkContainer {
private:
    std::set<BaseDataLinkIn::SPtr > m_links_input;
    std::set<BaseDataLinkOut::SPtr > m_links_output;
    std::set<BaseDataLinkInOut::SPtr > m_links_inoutput;
    std::set<BaseDataLinkContainer::SPtr > m_data_output;
    std::set<BaseDataListInput::SPtr > m_links_listinput;
    std::set<Signal::SPtr>  m_links_signal;


public:

    typedef std::map<ExecutionKey, std::set<TaskInputs *> > ExecInputMap;
    typedef std::map<ExecutionKey, std::set<TaskRequirements *> > ExecRequirementMap;
    typedef std::map<void *, std::vector<LocalTask::SPtr> > InstalledTasks;


    typedef std::shared_ptr<TaskNode> SPtr;
    typedef std::weak_ptr<TaskNode> WPtr;

    class InternalStreamOut {
    public:
        InternalStreamOut(TaskNode * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (m_object->d_printLog.getValue())
                std::cout << "\033[32m[INFO] "<<m_object->getName()<<" : \033[0m" <<str;
            m_object->stream << "[INFO] : " << str;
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
            std::cerr << "\033[31m[ERROR] "<<m_object->getName()<<" : \033[0m" <<str;
            m_object->stream << "[ERROR] : " << str;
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

    const std::set<BaseDataLinkIn::SPtr> & getInputLinks() const { return m_links_input; }

    const std::set<BaseDataLinkOut::SPtr> & getOutputLinks() const { return m_links_output; }

    const std::set<BaseDataLinkInOut::SPtr> & getInOutputLinks() const { return m_links_inoutput; }

    const std::set<BaseDataLinkContainer::SPtr> & getOutputData() const { return m_data_output; }

    const std::set<Signal::SPtr> & getSignal() const { return m_links_signal; }

    const std::set<BaseDataListInput::SPtr> & getDataListInput() const { return m_links_listinput; }

    LocalTask::TaskConstructor installTask(const std::string & sub_name, std::function<void(TaskEvent *)> f) {
        LocalTask::SPtr t = LocalTask::SPtr(new LocalTask(this, sub_name, f)); //it is put in a shared point no delete
        t->m_exec_id = m_tasks.size();
        m_tasks.push_back(t);
        return LocalTask::TaskConstructor(t);
    }

	void uninstallTask(LocalTask::SPtr t) {
        for (int i=m_tasks.size()-1;i>=0;i--) {
            if (m_tasks[i] == t) {
                m_tasks.erase(m_tasks.cbegin()+i);

                //rebuild exec id
                //removing tasks perserve sorting.
                //Therefore it's not necessary to resort tasks in links
                for (unsigned j=0;j<m_tasks.size();j++) {
                    m_tasks[i]->m_exec_id = j;
                }

                //uninstall task from links
                t->uninstall();
            }
        }
    }

    size_t getId() const override { return BaseNode::getId();}

    const std::type_info& getTypeInfo() const {
        return typeid(*this);
    }

    const std::vector<LocalTask::SPtr> & getTasks() const { return m_tasks; }

    const std::stringstream& getInternalStream() const { return stream; }

    inline BaseParameter::WPtr getParam(const std::string & name) {
        return getObjectFromName(name,m_setParams);
    }

    inline BaseDataLinkIn::WPtr getInputLink(const std::string & name) {
        return getObjectFromName(name,m_links_input);
    }

    inline BaseDataLinkOut::WPtr getOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_output);
    }

    inline BaseDataLinkInOut::WPtr getInOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_inoutput);
    }

    inline BaseDataLinkContainer::WPtr getOutputData(const std::string & name) {
        return getObjectFromName(name,m_data_output);
    }

    inline Signal::WPtr getSignal(const std::string & name) {
        return getObjectFromName(name,m_links_signal);
    }

    inline BaseDataListInput::WPtr getDataListInput(const std::string & name) {
        return getObjectFromName(name,m_links_listinput);
    }

    void registerInputLink(BaseDataLinkIn * l) override {
        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
            if ((*it).get() == l) return;
        }

        m_links_input.insert(std::shared_ptr<BaseDataLinkIn>(l,ReleaseLinkDestroy));
    }

    void registerOutputLink(BaseDataLinkOut * l) override {
        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_links_output.insert(std::shared_ptr<BaseDataLinkOut>(l,ReleaseLinkDestroy));
    }

    void registerOutputData(BaseDataLinkContainer * l) override {
        for (auto it=m_data_output.cbegin();it!=m_data_output.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_data_output.insert(std::shared_ptr<BaseDataLinkContainer>(l,ReleaseLinkDestroy));
    }

    void registerInOutputLink(BaseDataLinkInOut * l) override {
        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_links_inoutput.insert(std::shared_ptr<BaseDataLinkInOut>(l,ReleaseLinkDestroy));
    }

    void registerSignal(Signal * l) override {
        for (auto it=m_links_signal.cbegin();it!=m_links_signal.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_links_signal.insert(std::shared_ptr<Signal>(l,ReleaseLinkDestroy));
    }

    void registerListInput(BaseDataListInput * l) override {
        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
            if ((*it).get() == l) return;
        }
        m_links_listinput.insert(std::shared_ptr<BaseDataListInput>(l,ReleaseLinkDestroy));
    }

    void unregisterInputLink(BaseDataLinkIn * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
            if ((*it).get() == l) {
                m_links_input.erase(it);
                return;
            }
        }
    }

    void unregisterOutputLink(BaseDataLinkOut * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
            if ((*it).get() == l) {
                m_links_output.erase(it);
                return;
            }
        }
    }

    void unregisterInOutputLink(BaseDataLinkInOut * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
            if ((*it).get() == l) {
                m_links_inoutput.erase(it);
                return;
            }
        }
    }

    void unregisterOutputData(BaseDataLinkContainer * l) override {
        for (auto it=m_data_output.cbegin();it!=m_data_output.cend();it++) {
            if ((*it).get() == l) {
                m_data_output.erase(it);
                return;
            }
        }
    }

    void unregisterSignal(Signal * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_signal.cbegin();it!=m_links_signal.cend();it++) {
            if ((*it).get() == l) {
                m_links_signal.erase(it);
                return;
            }
        }
    }

    void unregisterListInput(BaseDataListInput * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
            if ((*it).get() == l) {
                m_links_listinput.erase(it);
                return;
            }
        }
    }

    void notify_connection(BaseLink * l) override {
        notify_event(TaskEvent_Connection::create(l));
    }

    void notify_disconnection(BaseLink * l) override {
        notify_event(TaskEvent_Disconnection::create(l));
    }

    //This are the function that must be called to install event directly on the node (for instance to listen for task validation)
    template<class EVENT>
    void addRequirementTask(TaskRequirements * r) {
        ExecutionKey key = ExecutionKey::create<EVENT>();
        m_requirement_tasks[key].insert(r);
        addInstalledTask(NULL,r->getTask());
    }

    template<class EVENT>
    void delRequirementTask(TaskRequirements * r) {
        ExecutionKey key = ExecutionKey::create<EVENT>();
        auto it = m_requirement_tasks.find(key);
        if (it==m_requirement_tasks.cend()) return;

        it->second.erase(r);//delete the requirement (used as shared pointer)
        if (it->second.empty()) {// if the set of requirement on the event is empty =+> delete event
            m_requirement_tasks.erase(it);
        }
    }

    template<class EVENT>
    void addInputTask(TaskInputs * i) {
        ExecutionKey key = ExecutionKey::create<EVENT>();
        m_input_tasks[key].insert(i);
        addInstalledTask(NULL,i->getTask());
    }

    template<class EVENT>
    void delInputTask(TaskInputs * i) {
        ExecutionKey key = ExecutionKey::create<EVENT>();
        auto it = m_input_tasks.find(key);
        if (it==m_input_tasks.cend()) return;

        it->second.erase(i);//delete the requirement (used as shared pointer)
        if (it->second.empty()) {// if the set of requirement on the event is empty =+> delete event
            m_input_tasks.erase(it);
        }
    }

    void notify_event(const TaskEvent::SPtr & ev) const {
        notify_requirement_event(ev);
        notify_input_event(ev);
    }

    //const access for gui
    const InstalledTasks & getInstalledTasks() {
        return m_installed_tasks;
    }

    //const access for gui
    const ExecRequirementMap & getRequirementTasks() {
        return m_requirement_tasks;
    }

    //const access for gui
    const ExecInputMap & getInputTasks() {
        return m_input_tasks;
    }

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    std::vector<LocalTask::SPtr> m_tasks;

    //These function trigger even that come from the node itself
    inline void notify_requirement_event(const TaskEvent::SPtr & ev) const {
        ExecutionKey key = ExecutionKey::create(ev->getTypeInfo());
        auto it = m_requirement_tasks.find(key);
        if (it == m_requirement_tasks.cend()) return;
        notify_requirement(ev.get(),NULL); //tasks on the node will be installed on NULL link
    }

    inline void notify_input_event(const TaskEvent::SPtr & ev) const {
        ExecutionKey key = ExecutionKey::create(ev->getTypeInfo());
        auto it = m_input_tasks.find(key);
        if (it == m_input_tasks.cend()) return;
        notify_input(ev.get(),NULL); //tasks on the node will be installed on NULL link
    }

    ExecInputMap m_input_tasks; //event linstening for input of tasks
    ExecRequirementMap m_requirement_tasks; //event linstening for checking requirements of tasks




private:
    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::set<std::shared_ptr<T> > & ctx) {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

    static void ReleaseLinkDestroy(BaseLink*) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
    }

    inline void clearLinkFromTasks(BaseLink * l) {
        for (unsigned i=0;i<m_tasks.size();i++) {
            m_tasks[i]->clearLinkFromTasks(l);
        }
    }




    //The following function trigger the task or requirements
    //these function may be called either by the node or by datacontainers

    virtual void notify_input(void * key, TaskEvent * ev) const override {

    }

    virtual void notify_requirement(void * key, TaskEvent * ev) const override {

    }


    inline void addInstalledTask(void * link, LocalTask::SPtr t) {
        auto & tasks = m_installed_tasks[link];

        //test if the tasks already exist
        for (unsigned i=0;i<tasks.size();i++) {
            if (tasks[i]==t) return;
        }

        //add the task in the correct order
        unsigned pos_id = 0;
        //search for the if where to put the task
        while (pos_id<tasks.size()) {
            if (tasks[pos_id]->getExecId() > t->getExecId())
                break;
            pos_id++;
        }

        //reserve space for task
        tasks.push_back(NULL);

        //shift all tasks right in the vector
        //note that this loop is not executed if the task is the last one
        for (unsigned i=tasks.size()-1;i>pos_id;i--) {
            tasks[i]=tasks[i-1];
        }

        //add the task at the correct location
        tasks[pos_id] = t;
    }

    inline void delInstalledTask(BaseLink * link, LocalTask::SPtr t) {
        //find the event
        auto it2 = m_installed_tasks.find(link);
        if (it2==m_installed_tasks.cend()) return;

        //remove the task sptr
        auto & tasks = it2->second;
        for (int i=tasks.size()-1;i>=0;i--) {
            if (tasks[i] == t) {
                tasks.erase(tasks.cbegin()+i);
            }
        }

        //clear event
        if (it2->second.empty())
            m_installed_tasks.erase(it2);
    }

    InstalledTasks m_installed_tasks;
};


}
