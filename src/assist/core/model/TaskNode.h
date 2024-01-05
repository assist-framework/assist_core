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

class TaskNode : public BaseNode, public virtual BaseLinkContainer, public SignalHandler {
    friend class LocalTask;
protected:
    std::set<BaseDataLinkIn::SPtr > m_links_input;
    std::set<BaseDataLinkOut::SPtr > m_links_output;
    std::set<BaseDataLinkInOut::SPtr > m_links_inoutput;
    std::set<BaseDataLinkContainer::SPtr > m_data_output;
    std::set<BaseDataListInput::SPtr > m_links_listinput;
    std::set<SignalIn::SPtr>  m_links_signal_in;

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
    SignalOut<TaskEvent_Connection> signal_connection;
    SignalOut<TaskEvent_Disconnection> signal_disconnection;

    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    TaskNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
    , signal_connection(initSignal(&signal_connection,"connection","Signal event called at connection"))
    , signal_disconnection(initSignal(&signal_disconnection,"discconnection","Signal event called at connection"))
    , sout(this)
    , serr(this)
    , sendl(this)
    , m_internalData(this)
    {}

    virtual ~TaskNode() {}

    void setName(const std::string & name) override { d_name.setValue(name); }

    virtual const std::string & getName() const override { return d_name.getValue(); }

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

    const std::set<SignalIn::SPtr> & getInputSignals() const { return m_links_signal_in; }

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

    const std::type_info& getTypeInfo() const override {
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

    virtual SignalIn::WPtr getInputSignal(const std::string & name) {
        return getObjectFromName(name,m_links_signal_in);
    }

    virtual BaseSignalOut::WPtr getOutputSignal(const std::string & name) {
        return getObjectFromName(name,getOutputSignals());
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

    void registerInputSignal(SignalIn * l) override {
        for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterInputSignal(l);

        m_links_signal_in.insert(std::shared_ptr<SignalIn>(l,ReleaseLinkDestroy));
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

    void unregisterInputSignal(SignalIn * l) override {
        clearLinkFromTasks(l);

        for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
            if ((*it).get() == l) {
                m_links_signal_in.erase(it);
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
        signal_connection.notify_event(l);
    }

    void notify_disconnection(BaseConnectableLink * l) override {
        signal_disconnection.notify_event(l);
    }

    inline void clearLinkFromTasks(BaseLink * l) {
        for (unsigned i=0;i<m_tasks.size();i++) {
            m_tasks[i]->clearLinkFromTasks(l);
        }
    }

    virtual void load_object(core::helper::TreeElement::SPtr node) override;

    virtual void save_object(core::helper::TreeElement::SPtr node) override;

    virtual bool load_connection(core::helper::TreeElement::SPtr connection) override;

    virtual void save_connection(core::helper::TreeElement::SPtr root) override;

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    std::vector<LocalTask::SPtr> m_tasks;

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
