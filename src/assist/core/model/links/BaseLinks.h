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

namespace assist::core {

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseLink : public virtual Base, public virtual InternalDataOwner {
public:
    typedef std::shared_ptr<BaseLink> SPtr;
    typedef std::weak_ptr<BaseLink> WPtr;

    class InitLink {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseLinkContainer * m_owner;

        InitLink(const std::string & name, const std::string & help, BaseLinkContainer * o)
        : m_name(name),  m_help(help), m_owner(o) {}
	};

	BaseLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

	const std::string & getName() const { return m_name; }

    void setName(const char * n) { m_name = std::string(n); }

    BaseLinkContainer * getOwner() { return m_owner; }

protected:
    std::string m_name;
    std::string m_help;
    BaseLinkContainer * m_owner;

    virtual void notify_event(TaskEvent::UPtr& e)  = 0;
};

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink : public BaseLink {
public:
    typedef std::shared_ptr<BaseDataLink> SPtr;
    typedef std::weak_ptr<BaseDataLink> WPtr;

    BaseDataLink(const BaseLink::InitLink & init)
    : BaseLink(init) {}

    virtual ~BaseDataLink() = default;

    virtual bool isConnected() const = 0;

    //test is the link is actually linked to a real data. This is usefull for inout that may be connected to another inout but not yet to a data
    virtual bool isConnectedToData() const = 0;

    virtual bool canConnect(BaseDataContainer * l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual BaseDataContainer * getLinked() const = 0;

    virtual void disconnect() = 0;

	virtual void dataDeleted() = 0;

    virtual long getNumberOfModification() const = 0;

    virtual void incrementNumberOfModification() = 0;


protected:
    virtual void notify_event(TaskEvent::UPtr& e) override {
        m_owner->notify_link(e,this);
    }
};


class BaseDataLinkIn : public BaseDataLink, public virtual DataListener, public virtual BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataLinkIn> SPtr;
    typedef std::weak_ptr<BaseDataLinkIn> WPtr;

    BaseDataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

    const std::string & getName() const { return m_name; }

    virtual ~BaseDataLinkIn() {
        m_owner->unregisterInputLink(this);
    }

    void notify_data(TaskEvent::UPtr& ev) override {
        m_owner->notify_link(ev,this);
    }

    void notify_data_deleted(BaseDataContainer* ) override	{ dataDeleted(); }
};

class BaseDataLinkOut : public BaseDataLink, public DataListener {
public:
    typedef std::shared_ptr<BaseDataLinkOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkOut> WPtr;

    BaseDataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

//    const std::string & getName() const override { return m_name; }

    virtual ~BaseDataLinkOut() {
        m_owner->unregisterOutputLink(this);
    }

    void notify_data(TaskEvent::UPtr& ev) override {
        notify_event(ev);
    }

    void notify_data_deleted(BaseDataContainer* ) override	{
        dataDeleted();
    }

};

class BaseDataLinkInOut : public BaseDataLink, public DataListener,  public virtual BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataLinkInOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkInOut> WPtr;

    BaseDataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLink(init)
    , m_callback([&](TaskEvent::UPtr&){}){}

    const std::string & getName() const { return m_name; }

    virtual void notify_event(TaskEvent::UPtr& e) override {
        m_owner->notify_link(e,this);

        for (auto it=this->m_listener.cbegin();it!=this->m_listener.cend();it++) {
            (*it)->notify_data(e);
        }

        m_callback(e);
    }

    void notify_data(TaskEvent::UPtr& ev) override {
        notify_event(ev);
//        for (auto it=this->m_listener.cbegin();it!=this->m_listener.cend();it++) {
//            (*it)->notify_data(ev);
//        }
    }

    void notify_data_deleted(BaseDataContainer* ) override {
        dataDeleted();
    }

    void setCallback(std::function<void(TaskEvent::UPtr&)> f) {
        m_callback = f;
    }

private:
    std::function<void(TaskEvent::UPtr&)> m_callback;
};


class BaseDataListInput : public BaseLink, public DataListener {
public:
    typedef std::shared_ptr<BaseDataListInput> SPtr;
    typedef std::weak_ptr<BaseDataListInput> WPtr;

    BaseDataListInput(const BaseLink::InitLink & init)
    : BaseLink(init) {}

    virtual const std::set<BaseDataContainer*> & getLinked() const = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual void disconnect(BaseDataContainer * l) = 0;

    virtual bool isConnected(BaseDataContainer * l) = 0;

    virtual bool canConnect(BaseDataContainer * l) = 0;
};


}
