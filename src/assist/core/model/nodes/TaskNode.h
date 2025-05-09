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

#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/LocalTask.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class TaskNode : public BaseNode, public TaskContainer, public BaseLinkContainer {
public:
    typedef std::shared_ptr<TaskNode> SPtr;
    typedef std::weak_ptr<TaskNode> WPtr;

    virtual ~TaskNode() {

    }

//    void setName(const std::string & name) { BaseNode::setName(name); }

    const std::string & getName() const { return BaseNode::getName();}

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

    core::BaseConnectable * getConnectable(const std::string & name) override {
        auto it = getConnectableIterator();
        while (!it->end()) {
            core::BaseConnectable * pin = it->get();
            if (pin->getName() == name) return pin;
            it->next();
        }
        return NULL;
    }

    void unregisterConnectable(BaseConnectable * l) override {
        clearLinkFromTasks(l);
    }

    inline std::weak_ptr<BaseDataLinkIn> getInputLink(const std::string & name) {
        return getObjectFromName(name,m_links_input);
    }

    inline std::weak_ptr<BaseDataLinkOut> getOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_output);
    }

    inline std::weak_ptr<BaseDataLinkInOut> getInOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_inoutput);
    }

    inline std::weak_ptr<BaseSignalIn> getInputSignal(const std::string & name) {
        return getObjectFromName(name,m_links_signal_in);
    }

    inline std::weak_ptr<BaseSignalOut> getOutputSignal(const std::string & name) {
        return getObjectFromName(name,m_signals);
    }

    inline std::weak_ptr<BaseDataListInput> getDataListInputs(const std::string & name) {
        return getObjectFromName(name,m_links_listinput);
    }

    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::vector<std::shared_ptr<T> > & ctx) const {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }


    template<class T>
    inline typename std::weak_ptr<T> getObjectFromName(std::string name,const std::set<std::shared_ptr<T> > & ctx) const {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return typename std::weak_ptr<T>();
    }

};


}
