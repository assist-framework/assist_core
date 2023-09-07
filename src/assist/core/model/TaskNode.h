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

class TaskNode : public BaseNode, public virtual BaseLinkContainer, public EventListener {
protected:
    std::set<BaseDataLinkIn::SPtr > m_links_input;
    std::set<BaseDataLinkOut::SPtr > m_links_output;
    std::set<BaseDataLinkInOut::SPtr > m_links_inoutput;
    std::set<BaseDataLinkContainer::SPtr > m_data_output;
    std::set<BaseDataListInput::SPtr > m_links_listinput;
    std::set<Signal::SPtr>  m_links_signal;

public:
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
                t->invalidate();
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

    virtual BaseDataLinkIn::WPtr getInputLink(const std::string & name) {
        return getObjectFromName(name,m_links_input);
    }

    virtual BaseDataLinkOut::WPtr getOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_output);
    }

    virtual BaseDataLinkInOut::WPtr getInOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_inoutput);
    }

    virtual BaseDataLinkContainer::WPtr getOutputData(const std::string & name) {
        return getObjectFromName(name,m_data_output);
    }

    virtual Signal::WPtr getSignal(const std::string & name) {
        return getObjectFromName(name,m_links_signal);
    }

    virtual BaseDataListInput::WPtr getDataListInput(const std::string & name) {
        return getObjectFromName(name,m_links_listinput);
    }

    void registerInputLink(BaseDataLinkIn * l) override {
        for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterInputLink(l);

        m_links_input.insert(std::shared_ptr<BaseDataLinkIn>(l,ReleaseLinkDestroy));
        l->m_owner = this;
    }

    void registerOutputLink(BaseDataLinkOut * l) override {
        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterOutputLink(l);

        m_links_output.insert(std::shared_ptr<BaseDataLinkOut>(l,ReleaseLinkDestroy));
        l->m_owner = this;
    }

    void registerOutputData(BaseDataLinkContainer * l) override {
        for (auto it=m_data_output.cbegin();it!=m_data_output.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterOutputData(l);

        m_data_output.insert(std::shared_ptr<BaseDataLinkContainer>(l,ReleaseLinkDestroy));
        l->m_owner = this;
    }

    void registerInOutputLink(BaseDataLinkInOut * l) override {
        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterInOutputLink(l);

        m_links_inoutput.insert(std::shared_ptr<BaseDataLinkInOut>(l,ReleaseLinkDestroy));
        l->m_owner = this;
    }

    void registerSignal(Signal * l) override {
        for (auto it=m_links_signal.cbegin();it!=m_links_signal.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterSignal(l);

        m_links_signal.insert(std::shared_ptr<Signal>(l,ReleaseLinkDestroy));
        l->m_owner = this;
    }

    void registerListInput(BaseDataListInput * l) override {
        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterListInput(l);

        m_links_listinput.insert(std::shared_ptr<BaseDataListInput>(l,ReleaseLinkDestroy));
        l->m_owner = this;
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

    void notify_connection(BaseConnectableLink * l) override {
        notify_event(TaskEvent_Connection::create(l));
    }

    void notify_disconnection(BaseConnectableLink * l) override {
        notify_event(TaskEvent_Disconnection::create(l));
    }

//    template<class EVENT>
//    void addListener(EventListener * r) {
//        ExecutionKey key = ExecutionKey::create<EVENT>();
//        m_listeners[key].insert(r);
//    }

//    template<class EVENT>
//    void delListener(EventListener * l) {
//        ExecutionKey key = ExecutionKey::create<EVENT>();
//        auto it = m_listeners.find(key);
//        if (it==m_listeners.cend()) return;

//        it->second.erase(l);//delete the requirement (used as shared pointer ie.e )

//        if (it->second.empty()) {//if the set os requirement on this link is empty ==> delete link
//            m_listeners.erase(it);
//        }
//    }

    void notify_event(const TaskEvent::SPtr & ev) const {
        auto key = ExecutionKey::create(ev->getTypeInfo());

        std::set<LocalTask*> tasks;
        auto it_req = m_requirements.find(key);
        if (it_req != m_requirements.cend()) {
//            std::cout << "ON " << core::helper::NameDecoder::decodeFullName(ev->getTypeInfo()) << " I SHOULD NOTIFY " << it_req->second.size() << " requirements " << std::endl;
            //first we notify the requirements
            for (auto it=it_req->second.cbegin();it!=it_req->second.cend();it++) {
                tasks.insert((*it)->getTask().get());
                (*it)->notifyEvent(ev);
            }
        }

//        std::cout << "ON " << core::helper::NameDecoder::decodeFullName(ev->getTypeInfo()) << " I SHOULD NOTIFY " << tasks.size() << " tasks " << std::endl;
        //now we test the validity of tasks whth a requirement changed
        for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
            (*it)->updateValidity();
        }

        auto it_in = m_inputs.find(key);
        if (it_in != m_inputs.cend()) {
//            std::cout << "ON " << core::helper::NameDecoder::decodeFullName(ev->getTypeInfo()) << " I SHOULD NOTIFY " << it_in->second.size() << " inputs " << std::endl;
            for (auto it=it_in->second.cbegin();it!=it_in->second.cend();it++) {
                (*it)->notifyEvent(ev);
            }
        }

        //search in the tasks (sorted) the ones that can be triggered on the inputs
        auto it_task = m_tasks_exec.find(key);
        if (it_task != m_tasks_exec.cend()) {
            //Warning !!! during execution of tasks
            //the following tasks may be uninstalled !
            auto it1=it_task->second.cbegin();
            while(it1 != it_task->second.cend()) {
                auto current = it1++;
                auto & task_to_execute = (*current).second;

                for (unsigned tid=0;tid<task_to_execute.size();tid++) {
                    LocalTask* task = task_to_execute[tid];
                    task->execute(ev.get());
                }
            }
        }
    }

    void addRequirement(ExecutionKey key,TaskRequirements * r) override {
        m_requirements[key].insert(r);
    }

    void addInput(ExecutionKey key,TaskInputs * i) override {
        m_inputs[key].insert(i);
    }

    void delRequirement(ExecutionKey key,TaskRequirements * r) override {
        auto it = m_requirements.find(key);
        if (it == m_requirements.cend()) return;

        it->second.erase(r);
        if (it->second.empty()) m_requirements.erase(it);
    }

    void delInput(ExecutionKey key,TaskInputs * i) override {
        auto it = m_inputs.find(key);
        if (it == m_inputs.cend()) return;

        it->second.erase(i);
        if (it->second.empty()) m_inputs.erase(it);
    }

    template<class EVENT>
    void add_task_on_event(TaskNode * i,LocalTask* t) {
        auto & installed_tasks = m_tasks_exec[ExecutionKey::create(typeid(EVENT))][i];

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

    template<class EVENT>
    void del_task_on_event(TaskNode * i,LocalTask* t) {
        auto it1 = m_tasks_exec.find(ExecutionKey::create(typeid(EVENT)));
        if (it1 == m_tasks_exec.cend()) return;

        auto it2 = it1->second.find(i);
        if (it2 == it1->second.cend()) return;

        std::vector<LocalTask* > & installed_tasks = it2->second;

        //remove the task sptr
        for (int i=installed_tasks.size()-1;i>=0;i--) {
            if (installed_tasks[i] == t) {
                installed_tasks.erase(installed_tasks.cbegin()+i);
            }
        }

        if (installed_tasks.empty())
            it1->second.erase(it2);

        if (it1->second.empty())
            m_tasks_exec.erase(it1);
    }

    const std::map<ExecutionKey, std::set<TaskRequirements*> > & getRequirementsMap() { return m_requirements; } //event linstening for input of tasks
    const std::map<ExecutionKey, std::set<TaskInputs*> > & getInputsMap() { return m_inputs; }
    const std::map<ExecutionKey, std::map<TaskNode*, std::vector<LocalTask*> > > & getExecMap() { return m_tasks_exec; }

    inline void clearLinkFromTasks(BaseLink * l) {
        for (unsigned i=0;i<m_tasks.size();i++) {
            m_tasks[i]->clearLinkFromTasks(l);
        }
    }


    void load_object(core::helper::TreeElement::SPtr node) override {
//        for (unsigned i=0;i<node->getChil)
        if (node->Attribute("id")) {
            size_t id;
            std::stringstream ss(node->Attribute("id"));
            ss>>id;
            setId(id);
        }

//        for (unsigned i=0;i<)
    }

    void save_object(core::helper::TreeElement::SPtr node) override {
        auto object = this;

        {
            helper::TreeElement::SPtr component = helper::TreeElement::create(object->getClassName());

            if (! object->getTemplateName().empty()) {
                component->setAttribute("template", object->getTemplateName());
            }
            if (! object->getNamespaceName().empty()) {
                component->setAttribute("namespace", object->getNamespaceName());
            }


            for (auto itd=object->getParams().cbegin();itd!=object->getParams().cend();itd++) {
                auto d = (*itd);
                component->setAttribute(d->getName(), d->getValueString());
            }

            component->setAttribute("id",object->getId());

            node->insertEndChild(component);
        }

        core::helper::TreeElement::SPtr root = node->getRoot();

        //Do input links
        for (auto itd=object->getInputLinks().cbegin();itd!=object->getInputLinks().cend();itd++) {
            auto d = (*itd);
            if(d->isConnected()) {
                helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
                connection->insertEndChild(src);
                connection->insertEndChild(dst);
                root->insertEndChild(connection);

                src->setAttribute("id",getId());
                src->setAttribute("pin", d->getName());
                src->setAttribute("type", "in");

                BaseDataNode* dataNodePtr;
                BaseDataLinkInOut* dataLinkInOutPtr;
                BaseDataLinkContainer* dataLinkContainerPtr;
                if((dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked()))) { //Optimization to avoid doing all the dynamic casts                    
                    dst->setAttribute("id",dataNodePtr->getId());
                    dst->setAttribute("type","data");
                } else if((dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    dst->setAttribute("id",dataLinkInOutPtr->getOwner()->getId());
                    dst->setAttribute("pin",dataLinkInOutPtr->getName());
                    dst->setAttribute("type","inout");
                } else if((dataLinkContainerPtr = dynamic_cast<BaseDataLinkContainer*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    dst->setAttribute("id",dataLinkContainerPtr->getOwner()->getId());
                    dst->setAttribute("pin",dataLinkContainerPtr->getName());
                    dst->setAttribute("type","out");
                }
            }
        }

        //Do output links
        for (auto itd=object->getOutputLinks().cbegin();itd!=object->getOutputLinks().cend();itd++) {
            auto d = (*itd);

            if(d->isConnected()) {
                helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
                connection->insertEndChild(src);
                connection->insertEndChild(dst);
                root->insertEndChild(connection);

                src->setAttribute("id",getId());
                src->setAttribute("pin", d->getName());
                src->setAttribute("type", "out");

                if(BaseDataNode* dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked())) {
                    dst->setAttribute("id",dataNodePtr->getId());
                    dst->setAttribute("type","data");
                }
            }
        }


        //Do output links
        for (auto itd=object->getInOutputLinks().cbegin();itd!=object->getInOutputLinks().cend();itd++) {
            auto d = (*itd);

            if(d->isConnected()) {
                helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
                connection->insertEndChild(src);
                connection->insertEndChild(dst);
                root->insertEndChild(connection);

                src->setAttribute("id",getId());
                src->setAttribute("pin", d->getName());
                src->setAttribute("type", "inout");

                BaseDataNode* dataNodePtr;
                BaseDataLinkInOut* dataLinkInOutPtr;
                BaseDataLinkContainer* dataLinkContainerPtr;
                if((dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    dst->setAttribute("id",dataNodePtr->getId());
                    dst->setAttribute("type","data");
                } else if((dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    dst->setAttribute("id",dataLinkInOutPtr->getOwner()->getId());
                    dst->setAttribute("pin",dataLinkInOutPtr->getName());
                    dst->setAttribute("type","inout");
                } else if((dataLinkContainerPtr = dynamic_cast<BaseDataLinkContainer*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    dst->setAttribute("id",dataLinkContainerPtr->getOwner()->getId());
                    dst->setAttribute("pin",dataLinkContainerPtr->getName());
                    dst->setAttribute("type","out");
                }

            }
        }

        //Do signalIn links
        for (auto itd=object->getSignal().cbegin();itd!=object->getSignal().cend();itd++) {
            auto d = (*itd);

            for(BaseDataContainer* sig : d->getLinked()) {
                helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
                connection->insertEndChild(src);
                connection->insertEndChild(dst);
                root->insertEndChild(connection);

                src->setAttribute("id",getId());
                src->setAttribute("pin", d->getName());
                src->setAttribute("type", "signal");

                if (BaseDataLinkContainer * dlc = dynamic_cast<BaseDataLinkContainer*>(sig)) {
                    dst->setAttribute("id",dlc->getOwner()->getId());
                    dst->setAttribute("pin",sig->getName());
                    dst->setAttribute("type","out");
                } else if (BaseDataLinkInOut * dlio = dynamic_cast<BaseDataLinkInOut*>(sig)) {
                    dst->setAttribute("id",dlio->getOwner()->getId());
                    dst->setAttribute("pin",sig->getName());
                    dst->setAttribute("type","inout");
                } else if (BaseDataNode * dc = dynamic_cast<BaseDataNode*>(sig)) {
                    dst->setAttribute("id",dc->getId());
                    dst->setAttribute("type","data");
                }
            }
        }

        //Do datalist links
        for (auto itd=object->getDataListInput().cbegin();itd!=object->getDataListInput().cend();itd++) {
            auto d = (*itd);

            for(BaseDataContainer* sig : d->getLinked()) {
                helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
                connection->insertEndChild(src);
                connection->insertEndChild(dst);
                root->insertEndChild(connection);

                src->setAttribute("id",getId());
                src->setAttribute("pin", d->getName());
                src->setAttribute("type", "list");

                if (BaseDataLinkContainer * dlc = dynamic_cast<BaseDataLinkContainer*>(sig)) {
                    dst->setAttribute("id",dlc->getOwner()->getId());
                    dst->setAttribute("pin",sig->getName());
                    dst->setAttribute("type","out");
                } else if (BaseDataNode * dc = dynamic_cast<BaseDataNode*>(sig)) {
                    dst->setAttribute("id",dc->getId());
                    dst->setAttribute("type","data");
                }
            }
        }

    }

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    std::vector<LocalTask::SPtr> m_tasks;

    std::map<ExecutionKey, std::set<TaskRequirements*> > m_requirements; //event linstening for input of tasks
    std::map<ExecutionKey, std::set<TaskInputs*> > m_inputs;
    std::map<ExecutionKey, std::map<TaskNode*, std::vector<LocalTask*> > > m_tasks_exec;

protected:
    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::set<std::shared_ptr<T> > & ctx) {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

    static void ReleaseLinkDestroy(BaseLink* l) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
        l->m_owner = NULL;
    }



};


}
