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


    void unregisterInputLink(BaseDataLinkIn * l) {
        clearLinkFromTasks(l);
        BaseNode::unregisterInputLink(l);
    }

    void unregisterOutputLink(BaseDataLinkOut * l) {
        clearLinkFromTasks(l);
        BaseNode::unregisterOutputLink(l);
    }

    void unregisterInOutputLink(BaseDataLinkInOut * l) {
        clearLinkFromTasks(l);
        BaseNode::unregisterInOutputLink(l);
    }

    void unregisterInputSignal(BaseSignalIn * l) {
        clearLinkFromTasks(l);
        BaseNode::unregisterInputSignal(l);
    }

    void unregisterListInput(BaseDataListInput * l) {
        clearLinkFromTasks(l);
        BaseNode::unregisterListInput(l);
    }

    inline InitSignalIn initSignal(BaseSignalIn * /*l*/, const char * name, const char * help) {
        return InitSignalIn(name,help,this);
    }

    inline InitSignalOut initSignal(BaseSignalOut * /*l*/, const char * name, const char * help) {
        return InitSignalOut(name,help,this);
    }

protected:
    std::vector<LocalTask::SPtr> m_tasks;

private:
    void setup() override {
        m_className = core::helper::NameDecoder::decodeClassName(typeid(*this));
        m_templateName = core::helper::NameDecoder::decodeTemplateName(typeid(*this));
        m_namespaceName = core::helper::NameDecoder::decodeNamespaceName(typeid(*this));
        setName(m_className + std::to_string(getNbCreatedNodes()));
    }
};


}
