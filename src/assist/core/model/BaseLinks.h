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
    typedef std::shared_ptr<BaseLink> SPtr;
    typedef std::weak_ptr<BaseLink> WPtr;

    BaseLink(const BaseInitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

    const std::string & getName() const { return m_name; }

    void setName(const char * n) { m_name = std::string(n); }

    BaseLinkContainer * getOwner() { return m_owner; }

    const std::string & getHelp() const override { return m_help; }

    void setLinkOwner(BaseLinkContainer * o) {
        m_owner = o;
    }

    const std::string getOwnerName() const override {
        if (m_owner == NULL) {
            std::cerr << getName() << " has no owner" << std::endl;
            return "???";
        }
        return m_owner->getName();
    }

protected:
    std::string m_name;
    std::string m_help;
    BaseLinkContainer * m_owner;
};

class BaseDataLinkIn : public BaseLink, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataLinkIn> SPtr;
    typedef std::weak_ptr<BaseDataLinkIn> WPtr;

    BaseDataLinkIn(const BaseInitLink & init)
    : BaseLink(init) {}

    void add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override {
        std::vector<BaseConnectable*> connected;
        getInputs(connected);

        for (unsigned c=0;c<connected.size();c++)
            connected[c]->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override {
        std::vector<BaseConnectable*> connected;
        getInputs(connected);

        for (unsigned c=0;c<connected.size();c++)
            connected[c]->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "in"; }

    void notify_deleted(BaseConnectable * l) override {
        delInput(l);
    }

    virtual BaseDataContainer * getLinked() const = 0;

    virtual std::shared_ptr<BaseDataLinkIn> createShared() = 0;
};

class BaseDataLinkOut : public BaseLink, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataLinkOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkOut> WPtr;

    BaseDataLinkOut(const BaseInitLink & init)
    : BaseLink(init) {}

    void add_task_on_event(const std::type_info & /*info*/, BaseConnectable * /*i*/,LocalTask* /*t*/) override {
//        std::vector<BaseConnectable*> connected;
//        getOutputs(connected);

//        for (unsigned c=0;c<connected.size();c++)
//            connected[c]->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & /*info*/, BaseConnectable * /*i*/,LocalTask* /*t*/) override {
//        std::vector<BaseConnectable*> connected;
//        getOutputs(connected);

//        for (unsigned c=0;c<connected.size();c++)
//            connected[c]->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "out"; }

    void notify_deleted(BaseConnectable * l) override {
        delOutput(l);
    }

    virtual BaseDataContainer * getLinked() const = 0;

    virtual std::shared_ptr<BaseDataLinkOut> createShared() = 0;
};

class BaseDataLinkInOut : public BaseLink, public BaseDataContainer, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataLinkInOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkInOut> WPtr;

    BaseDataLinkInOut(const BaseInitLink & init)
    : BaseLink(init)
    , BaseDataContainer()
    , m_link_valid(false)
    {}

    const std::string & getHelp() const { return m_help; }

    inline bool isLocalValid() { return hasInput() && m_link_valid; }


    const std::string & getName() const { return m_name; }

    virtual const char * getType() { return "inout"; }

    void notify_deleted(BaseConnectable * l) override {
        delInput(l);
        delOutput(l);
    }

    virtual BaseDataContainer * getLinked() const = 0;

protected:

    bool m_link_valid;
};

class BaseDataListInput : public BaseLink, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataListInput> SPtr;
    typedef std::weak_ptr<BaseDataListInput> WPtr;

    BaseDataListInput(const BaseInitLink & init)
    : BaseLink(init) {}

    void add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override {
        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
            (*it)->add_task_on_event(info,i,t);
        }
    }

    void del_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override {
        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
            (*it)->del_task_on_event(info,i,t);
        }
    }

    virtual const std::vector<BaseDataContainer*> & getLinked() const = 0;

    void notify_deleted(BaseConnectable * l) override {
        delInput(l);
    }

    virtual const char * getType() { return "list"; }

    virtual bool isConnected(BaseDataContainer * l) = 0;

};


}
