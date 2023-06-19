#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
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


class BaseDataListInput : public BaseLink, public DataListener {
public:
    BaseDataListInput(const BaseLink::InitLink & init)
    : BaseLink(init) {}

    virtual const std::set<BaseDataContainer*> & getLinked() const = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual void disconnect(BaseDataContainer * l) = 0;

    virtual bool isConnected(BaseDataContainer * l) = 0;

    virtual bool canConnect(BaseDataContainer * l) = 0;
};

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
template<class T>
class DataListInput : public BaseDataListInput {
public:

    DataListInput(const BaseLink::InitLink & init)
    : BaseDataListInput(init)
    , m_last_data_change(NULL)
    , m_internalData(this)
    , m_caster(CanCast::create(typeid(T))) {
        init.m_owner->registerListInput(this);
    }

//    const std::string & getName() const override { return m_name; }

    const std::set<BaseDataContainer*> & getLinked() const override { return m_connectedLinks; }

    bool isConnected(BaseDataContainer * l) override {
        return (m_connectedLinks.find(l)!=m_connectedLinks.end());
    }

    void connect(BaseDataContainer * l) override {
        if(!canConnect(l)) return;

        m_connectedLinks.insert(l);
        l->addListener(this);
//		l->connect(this);
//		onConnection(l);

        m_last_data_change = l;
		core::TaskEvent::UPtr connection = TaskEvent_Connection::create();
		core::TaskEvent::UPtr modification = TaskEvent_Modification::create(l);
        notify_event(connection);
        notify_event(modification);
    }

    void disconnect(BaseDataContainer * l) override {
        if(!l) return;

        l->delListener(this);
        m_connectedLinks.erase(l);

        m_last_data_change = l;

		core::TaskEvent::UPtr disconnection = TaskEvent_Disconnection::create();
		core::TaskEvent::UPtr modification = TaskEvent_Modification::create(l);
		notify_event(disconnection);
		notify_event(modification);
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

    bool canConnect(BaseDataContainer * l) override {
        if(!l) return false;

        auto it = m_connectedLinks.find(l);
        if (it != m_connectedLinks.cend()) return false;;

        return m_caster->canCast(l->getTypeInfo());
    }

    BaseDataContainer * getLastDataChange() {
        return m_last_data_change;
    }

    const T & getLastValueChange() {
        return (*reinterpret_cast<T*>(m_last_data_change->getValueVoid()));
    }


    inline InternalDataContainer & internalData() { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    class ConstListIterator {
    public:
        inline ConstListIterator(const std::set<BaseDataContainer*>::const_iterator & it) : m_iterator(it) {}

        inline bool operator!=(const ConstListIterator & it) const { return m_iterator!=it.m_iterator; }

        inline const T & operator*() const { return (*reinterpret_cast<T*>((*m_iterator)->getValueVoid())); }

        inline void operator++(int) { m_iterator++; }
    private:
        std::set<BaseDataContainer*>::const_iterator m_iterator;
    };

    ConstListIterator cbegin() const { return ConstListIterator(m_connectedLinks.cbegin()); }

    ConstListIterator cend() const { return ConstListIterator(m_connectedLinks.cend()); }

    unsigned sizeConnected() { return m_connectedLinks.size(); }

protected:
    void notify_event(TaskEvent::UPtr& e) override {
        m_owner->notify_link(e,this);
    }

    BaseDataContainer * m_last_data_change;
    std::set<BaseDataContainer*> m_connectedLinks;
    InternalDataContainer m_internalData;
    CanCast::UPtr m_caster;
};


}


namespace assist {

using Signal=core::Signal;
using BaseDataListInput=core::BaseDataListInput;

template<class T>
using DataListInput=core::DataListInput<T>;

}
