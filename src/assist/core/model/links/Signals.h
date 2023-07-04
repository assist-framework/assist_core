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
class Signal : public BaseLink, public DataListener {
public:
    typedef std::shared_ptr<Signal> SPtr;
    typedef std::weak_ptr<Signal> WPtr;

    Signal(const BaseLink::InitLink & init)
    : BaseLink(init)
    , m_last_data_change(NULL)
    , m_internalData(this) {
        init.m_owner->registerSignal(this);
    }

//    const std::string & getName() const override { return m_name; }

    virtual const std::set<BaseDataContainer*> & getLinked() const { return m_connectedLinks; }

    virtual bool isConnected(BaseDataContainer * l) {
		return (m_connectedLinks.find(l)!=m_connectedLinks.end());
    }

    virtual void connect(BaseDataContainer * l) {
        if (! canConnect(l)) return;

		m_connectedLinks.insert(l);
        l->addListener(this);
//		l->connect(this);
//		onConnection(l);

        m_last_data_change = l;
        TaskEvent_Connection::UPtr tempEvent = TaskEvent_Connection::create();
        notify_event(tempEvent);
    }

    virtual void disconnect(BaseDataContainer * l) {
		if(!l) return;
		if(!isConnected(l)) return;

        l->delListener(this);
		m_connectedLinks.erase(l);

        m_last_data_change = l;
        TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
        notify_event(tempEvent);
    }

    void notify_data(TaskEvent::UPtr& ev) override {
        if (ev->dynamicType() == TaskEvent_Modification::staticType())
            m_last_data_change = ((TaskEvent_Modification*) ev.get())->getData();
        else
            m_last_data_change = NULL;

        notify_event(ev);
    }

    void notify_data_deleted(BaseDataContainer * d) override {
        m_last_data_change = d;
        disconnect(d);
    }

    virtual bool canConnect(BaseDataContainer * l) {
        auto it = m_connectedLinks.find(l);
        return it == m_connectedLinks.cend();
    }

    BaseDataContainer * getLastDataChange() {
        return m_last_data_change;
    }

    inline InternalDataContainer & internalData() { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(Signal); }

protected:
    void notify_event(TaskEvent::UPtr& e) override {
        m_owner->notify_link(e,this);
    }

    BaseDataContainer * m_last_data_change;
    std::set<BaseDataContainer*> m_connectedLinks;
    InternalDataContainer m_internalData;
};

}


namespace assist {

using Signal=core::Signal;
using BaseDataListInput=core::BaseDataListInput;

}
