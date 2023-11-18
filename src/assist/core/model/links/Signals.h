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

#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class Signal : public BaseDataListInput {
public:
    typedef std::shared_ptr<Signal> SPtr;
    typedef std::weak_ptr<Signal> WPtr;

    Signal(const BaseLink::InitLink & init)
    : BaseDataListInput(init)
    , m_last_data_change(NULL)
    , m_internalData(this) {
        init.m_owner->registerSignal(this);
    }

    virtual ~Signal() {
        if (m_owner)
            m_owner->unregisterSignal(this);

        std::set<BaseDataContainer*> connected = m_connectedLinks;
        for (auto it=connected.cbegin();it!=connected.cend();it++) {
            disconnect(*it);
        }
    }

    virtual const std::set<BaseDataContainer*> & getLinked() const { return m_connectedLinks; }

    bool isConnected(BaseDataContainer * l) {
		return (m_connectedLinks.find(l)!=m_connectedLinks.end());
    }

    bool hasData(const BaseDataContainer * d) override {
        return m_connectedLinks.find((BaseDataContainer*) d)!=m_connectedLinks.cend();
    }

    void add_task_on_event(const std::type_info * info, TaskNode * i,LocalTask* t) override {
        if (m_last_data_change)
            m_last_data_change->add_task_on_event(info,i,t);
        else {
            for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
                (*it)->add_task_on_event(info,i,t);
            }
        }
    }

    void del_task_on_event(const std::type_info * info, TaskNode * i,LocalTask* t) override {
        if (m_last_data_change)
            m_last_data_change->del_task_on_event(info,i,t);
        else {
            for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
                (*it)->del_task_on_event(info,i,t);
            }
        }
    }

    void connect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (! canConnect(l->getTypeInfo())) return;

        l->addListner(this);
		m_connectedLinks.insert(l);
        m_last_data_change = l;
        if (m_owner) m_owner->notify_connection(this);
    }

    void disconnect(BaseDataContainer * l) {
		if(!l) return;
		if(!isConnected(l)) return;

        l->delListner(this);
        m_last_data_change = l;
        if (m_owner) m_owner->notify_disconnection(this);
		m_connectedLinks.erase(l);
    }

    bool canConnect(const std::type_info & ) override {
        return true;
    }

    BaseDataContainer * getLastDataChange() {
        return m_last_data_change;
    }

    inline InternalDataContainer & internalData() { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(Signal); }

    virtual const char * getType() { return "signal"; }

protected:
    BaseDataContainer * m_last_data_change;
    std::set<BaseDataContainer*> m_connectedLinks;
    InternalDataContainer m_internalData;
};

}


namespace assist {

using Signal=core::Signal;
using BaseDataListInput=core::BaseDataListInput;

}
