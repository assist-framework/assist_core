#pragma once

#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>

#include <assist/core/model/Base.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/BaseData.h>

namespace assist::core {


/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseLink : public virtual InternalDataOwner, public virtual ConnectableInputTask {
    friend class BaseLinkContainer;
public:
    BaseLink(const BaseInitLink & init)
    : InternalDataOwner()    
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

    const char * getName() const override { return m_name; }

    BaseLinkContainer * getOwner() { return m_owner; }

    const char * getHelp() const override { return m_help; }

    void setLinkOwner(BaseLinkContainer * o) {
        m_owner = o;
    }

    const std::string getOwnerPath() const override {
        return m_owner->getPath();
    }

protected:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;
};

class BaseDataLinkIn : public BaseLink {
public:
    BaseDataLinkIn(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerLinkIn(this);
    }

    virtual ~BaseDataLinkIn() {
        m_owner->unregisterLinkIn(this);
    }

    void add_task_on_event(const std::type_info & info,BaseLocalTask* t) override {
        auto & connected = getInputs();

        for (auto it=connected.cbegin();it!=connected.cend();it++)
            (*it)->add_task_on_event(info,t);
    }

    void del_task_on_event(const std::type_info & info, BaseLocalTask* t) override {
        auto & connected = getInputs();

        for (auto it=connected.cbegin();it!=connected.cend();it++)
            (*it)->del_task_on_event(info,t);
    }

    virtual const char * getType() { return "in"; }

    virtual BaseDataSignal * getLinked() const = 0;
};

class BaseDataLinkOut : public BaseLink, public virtual SignalContainer {
public:
    BaseDataLinkOut(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerLinkOut(this);
    }

    virtual ~BaseDataLinkOut() {
        m_owner->unregisterLinkOut(this);
    }

    const char * getHelp() const override { return m_help; }

    const char * getName() const override { return m_name; }

    // void add_task_on_event(const std::type_info & /*info*/, LocalTask* /*t*/) override {
//        std::vector<BaseConnectable*> connected;
//        getOutputs(connected);

//        for (unsigned c=0;c<connected.size();c++)
//            connected[c]->add_task_on_event(info,i,t);
    // }

    // void del_task_on_event(const std::type_info & /*info*/, LocalTask* /*t*/) override {
//        std::vector<BaseConnectable*> connected;
//        getOutputs(connected);

//        for (unsigned c=0;c<connected.size();c++)
//            connected[c]->del_task_on_event(info,i,t);
    // }

    virtual const char * getType() { return "out"; }

    virtual BaseDataSignal * getLinked() const = 0;

};

class BaseDataLinkInOut : public BaseLink, public BaseDataSignal {
public:
    BaseDataLinkInOut(const BaseInitLink & init)
    : BaseLink(init)
    , m_link_valid(false) {
        m_owner->registerLinkInOut(this);
    }

    virtual ~BaseDataLinkInOut() {
        m_owner->unregisterLinkInOut(this);
    }

    const char * getHelp() const override { return m_help; }

    inline bool isLocalValid() { return hasInput() && m_link_valid; }

    const char * getName() const override { return m_name; }

    virtual const char * getType() { return "inout"; }

    virtual BaseDataSignal * getLinked() const = 0;

protected:

    bool m_link_valid;
};

class BaseDataListInput : public BaseLink {
public:
    BaseDataListInput(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerListInput(this);
    }

    virtual ~BaseDataListInput() {
        m_owner->unregisterListInput(this);
    }

    void add_task_on_event(const std::type_info & info, BaseLocalTask* t) override {
        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
            (*it)->add_task_on_event(info,t);
        }
    }

    void del_task_on_event(const std::type_info & info, BaseLocalTask* t) override {
        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
            (*it)->del_task_on_event(info,t);
        }
    }

    virtual const std::vector<BaseDataSignal*> & getLinked() const = 0;

    virtual const char * getType() { return "list"; }

    virtual bool isConnected(BaseDataSignal * l) = 0;

};


}
