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
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class TaskNode : public BaseNode, public virtual TaskContainer {
    friend class LocalTask;
protected:
    std::vector<std::shared_ptr<BaseDataOut> > m_data_out;
    std::vector<std::shared_ptr<BaseDataLinkIn> > m_links_input;
    std::vector<std::shared_ptr<BaseDataLinkOut> > m_links_output;
    std::vector<std::shared_ptr<BaseDataLinkInOut> > m_links_inoutput;
    std::vector<std::shared_ptr<BaseDataListInput> > m_links_listinput;
    std::vector<std::shared_ptr<BaseSignalIn> > m_links_signal_in;

public:
    typedef std::shared_ptr<TaskNode> SPtr;
    typedef std::weak_ptr<TaskNode> WPtr;

    virtual ~TaskNode() {}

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

    void setName(const std::string & name) { BaseNode::setName(name); }

    const std::string & getName() const { return BaseNode::getName();}

    size_t getId() const override { return BaseNode::getId();}

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    const std::vector<LocalTask::SPtr> & getTasks() const { return m_tasks; }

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

    inline InitSignalIn initSignal(BaseSignalIn * /*l*/, const char * name, const char * help) {
        return InitSignalIn(name,help,this);
    }

    inline InitSignalOut initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
        return InitSignalOut(name,help,this);
    }

    const std::vector<std::shared_ptr<BaseParameter>> & getParams() const { return m_params; }

    const std::vector<std::shared_ptr<BaseDataOut>> & getDataOut() const { return m_data_out; }

    const std::vector<std::shared_ptr<BaseDataLinkIn>> & getInputLinks() const { return m_links_input; }

    const std::vector<std::shared_ptr<BaseDataLinkOut>> & getOutputLinks() const { return m_links_output; }

    const std::vector<std::shared_ptr<BaseDataLinkInOut>> & getInOutputLinks() const { return m_links_inoutput; }

    const std::vector<std::shared_ptr<BaseSignalIn>> & getInputSignals() const { return m_links_signal_in; }

    const std::vector<std::shared_ptr<BaseDataListInput>> & getDataListInput() const { return m_links_listinput; }

    virtual std::weak_ptr<BaseDataLinkIn> getInputLink(const std::string & name);

    virtual std::weak_ptr<BaseDataLinkOut> getOutputLink(const std::string & name);

    virtual std::weak_ptr<BaseDataLinkInOut> getInOutputLink(const std::string & name);

    virtual std::weak_ptr<BaseSignalIn> getInputSignal(const std::string & name);

    virtual std::weak_ptr<BaseDataListInput> getDataListInput(const std::string & name);

    virtual void registerConnectable(BaseConnectable * l) override {
        if (auto c = dynamic_cast<BaseParameter*>(l)) registerParameter(c);
        else if (auto c = dynamic_cast<BaseDataOut*>(l)) registerDataOut(c);
        else if (auto c = dynamic_cast<BaseDataLinkIn*>(l)) registerInputLink(c);
        else if (auto c = dynamic_cast<BaseDataLinkOut*>(l)) registerOutputLink(c);
        else if (auto c = dynamic_cast<BaseDataLinkInOut*>(l)) registerInOutputLink(c);
        else if (auto c = dynamic_cast<BaseSignalIn*>(l)) registerInputSignal(c);
        else if (auto c = dynamic_cast<BaseDataListInput*>(l)) registerListInput(c);
    }

    virtual void unregisterConnectable(BaseConnectable * l) override {
        clearLinkFromTasks(l);
        if (auto c = dynamic_cast<BaseParameter*>(l)) unregisterParameter(c);
        else if (auto c = dynamic_cast<BaseDataOut*>(l)) unregisterDataOut(c);
        else if (auto c = dynamic_cast<BaseDataLinkIn*>(l)) unregisterInputLink(c);
        else if (auto c = dynamic_cast<BaseDataLinkOut*>(l)) unregisterOutputLink(c);
        else if (auto c = dynamic_cast<BaseDataLinkInOut*>(l)) unregisterInOutputLink(c);
        else if (auto c = dynamic_cast<BaseSignalIn*>(l)) unregisterInputSignal(c);
        else if (auto c = dynamic_cast<BaseDataListInput*>(l)) unregisterListInput(c);
    }

protected:
    std::vector<LocalTask::SPtr> m_tasks;

    void registerDataOut(BaseDataOut * l);

    void registerInputLink(BaseDataLinkIn * l);

    void registerOutputLink(BaseDataLinkOut * l);

    void registerInOutputLink(BaseDataLinkInOut * l);

    void registerInputSignal(BaseSignalIn * l);

    void registerListInput(BaseDataListInput * l);

    void unregisterDataOut(BaseDataOut * l);

    void unregisterInputLink(BaseDataLinkIn * l);

    void unregisterOutputLink(BaseDataLinkOut * l);

    void unregisterInOutputLink(BaseDataLinkInOut * l);

    void unregisterInputSignal(BaseSignalIn * l);

    void unregisterListInput(BaseDataListInput * l);
};


}
