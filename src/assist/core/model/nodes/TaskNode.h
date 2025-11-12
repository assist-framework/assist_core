#pragma once

#include <set>
#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>
#include <memory>

#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class TaskNode : public virtual BaseNode, public virtual TaskContainer, public virtual BaseLinkContainer {
public:
    typedef std::shared_ptr<TaskNode> SPtr;
    typedef std::weak_ptr<TaskNode> WPtr;

    const char * getName() const override { return BaseNode::getName();}

    virtual const char * getHelp() const = 0;

    const std::string getPath() const override { return getName(); }

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    core::BaseConnectable * getConnectable(const std::string & name) override {
        if (auto res = getInputLink(name)) return res;
        if (auto res = getOutputLink(name)) return res;
        if (auto res = getInOutputLink(name)) return res;
        if (auto res = getOutputSignal(name)) return res;
        if (auto res = getDataListInput(name)) return res;
        if (auto res = getDataOut(name)) return res;
        return NULL;
    }

    inline BaseDataLinkIn* getInputLink(const std::string & name) {
        return getObjectFromName(name,m_links_input);
    }

    inline BaseDataLinkOut* getOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_output);
    }

    inline BaseDataLinkInOut* getInOutputLink(const std::string & name) {
        return getObjectFromName(name,m_links_inoutput);
    }

    // inline BaseSignalIn* getInputSignal(const std::string & name) {
    //     return getObjectFromName(name,m_links_signal_in);
    // }

    inline BaseSignalOut* getOutputSignal(const std::string & name) {
        return getObjectFromName(name,m_signals_out);
    }

    inline BaseDataListInput* getDataListInput(const std::string & name) {
        return getObjectFromName(name,m_links_listinput);
    }

    inline BaseDataOut* getDataOut(const std::string & name) {
        return getObjectFromName(name,m_data_out);
    }

    template<class T>
    inline T* getObjectFromName(std::string name,const std::vector<T* > & ctx) const {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return NULL;
    }


    template<class T>
    inline T* getObjectFromName(std::string name,const std::set<T* > & ctx) const {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return NULL;
    }

};


}
