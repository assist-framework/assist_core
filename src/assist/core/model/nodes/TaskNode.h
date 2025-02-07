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

class TaskNode : public BaseNode, public BaseLinkContainer, public TaskContainer {
    friend class LocalTask;

protected:
    std::vector<std::shared_ptr<BaseDataLinkIn> > m_links_input;
    std::vector<std::shared_ptr<BaseDataLinkOut> > m_links_output;
    std::vector<std::shared_ptr<BaseDataLinkInOut> > m_links_inoutput;
    std::vector<std::shared_ptr<BaseDataListInput> > m_links_listinput;
    std::vector<std::shared_ptr<BaseSignalIn> > m_links_signal_in;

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

    virtual const std::string & getName() const override { return d_name.getValue(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    inline BaseSignalIn::InitSignal initSignal(BaseSignalIn * /*l*/, const char * name, const char * help) {
        return typename BaseSignalIn::InitSignal(name,help,this);
    }

    inline BaseSignalOut::InitSignal initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
        return typename BaseSignalOut::InitSignal(name,help,this);
    }

    inline typename BaseLink::InitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
        return typename BaseLink::InitLink(name,help,this);
    }

    template<class T>
    inline typename DataLinkInOut<T>::InitLinkInout initData(DataLinkInOut<T> * , const T & v, const char * name, const char * help) {
        return typename DataLinkInOut<T>::InitLinkInout(v,name,help,this);
    }

    template<class T>
    inline typename DataLinkInOut<T>::InitLinkInoutValue initData(DataLinkInOut<T> * , const char * name, const char * help) {
        return typename DataLinkInOut<T>::InitLinkInoutValue(name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParams initData(Params<T> * , const T & v, const char * name, const char * help) {
        return typename Params<T>::InitParams(v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParamsValue initData(Params<T> * , const char * name, const char * help) {
        return typename Params<T>::InitParamsValue(name,help,this);
    }

    LocalTask::TaskConstructor installTask(const std::string & sub_name, std::function<void(TaskEvent *)> f) {
        LocalTask::SPtr t = LocalTask::SPtr(new LocalTask(this, sub_name, f)); //it is put in a shared point no delete
        t->setExecId(m_tasks.size());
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
                    m_tasks[i]->setExecId(j);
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

    void notify_connection(BaseConnectable * src,BaseConnectable * dst) override {
        signal_connection.notify_event(src,dst);
    }

    void notify_disconnection(BaseConnectable * src,BaseConnectable * dst) override {
        signal_disconnection.notify_event(src,dst);
    }

    inline void clearLinkFromTasks(BaseConnectable * l) {
        for (unsigned i=0;i<m_tasks.size();i++) {
            m_tasks[i]->clearLinkFromTasks(l);
        }
    }

    BaseConnectable * getConnectable(const std::string & name, const std::string & type) override;

    void load_object(core::helper::TreeElement::SPtr node) override;

    void save_object(core::helper::TreeElement::SPtr node) override;

    const std::vector<std::shared_ptr<BaseDataLinkIn>> & getInputLinks() const { return m_links_input; }

    const std::vector<std::shared_ptr<BaseDataLinkOut>> & getOutputLinks() const { return m_links_output; }

    const std::vector<std::shared_ptr<BaseDataLinkInOut>> & getInOutputLinks() const { return m_links_inoutput; }

    const std::vector<std::shared_ptr<BaseSignalIn>> & getInputSignals() const { return m_links_signal_in; }

    const std::vector<std::shared_ptr<BaseDataListInput>> & getDataListInput() const { return m_links_listinput; }

    virtual BaseDataLinkIn::WPtr getInputLink(const std::string & name) {
        return getObjectFromName(name,m_links_input);
    }

    virtual BaseDataLinkOut::WPtr getOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_output);
    }

    virtual BaseDataLinkInOut::WPtr getInOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_inoutput);
    }

    virtual BaseSignalIn::WPtr getInputSignal(const std::string & name) {
        return getObjectFromName(name,m_links_signal_in);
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

        m_links_input.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void registerOutputLink(BaseDataLinkOut * l) override {
        for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterOutputLink(l);

        m_links_output.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void registerInOutputLink(BaseDataLinkInOut * l) override {
        for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterInOutputLink(l);

        m_links_inoutput.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void registerInputSignal(BaseSignalIn * l) override {
        for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterInputSignal(l);

        m_links_signal_in.push_back(l->createShared());
        l->setLinkOwner(this);
    }

    void registerListInput(BaseDataListInput * l) override {
        for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
            if ((*it).get() == l) return;
        }

        if (l->getOwner()!=NULL)
            l->getOwner()->unregisterListInput(l);

        m_links_listinput.push_back(l->createShared());
        l->setLinkOwner(this);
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

    void unregisterInputSignal(BaseSignalIn * l) override {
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

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;
    std::vector<LocalTask::SPtr> m_tasks;

protected:

    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::vector<std::shared_ptr<T> > & ctx) const {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

private:
    void setup() override {
        m_className = core::helper::NameDecoder::decodeClassName(typeid(*this));
        m_templateName = core::helper::NameDecoder::decodeTemplateName(typeid(*this));
        m_namespaceName = core::helper::NameDecoder::decodeNamespaceName(typeid(*this));
        setName(m_className + std::to_string(getNbCreatedNodes()));
    }
};


}
