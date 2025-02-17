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

class BaseInitLink {
public:
    const std::string m_name;
    const std::string m_help;
    BaseLinkContainer * m_owner;

    BaseInitLink(const std::string & name, const std::string & help, BaseLinkContainer * o)
    : m_name(name),  m_help(help), m_owner(o) {}
};

template<class T>
class TInitLinkRef : public BaseInitLink {
public:
    T m_value;

    TInitLinkRef(const std::string & name, const std::string & help, BaseLinkContainer * o)
    : BaseInitLink(name,help,o)
    {}
};

template<class T>
class TInitLinkVal : public BaseInitLink {
public:
    const T & m_value;

    TInitLinkVal(const T & v, const std::string & name, const std::string & help, BaseLinkContainer * o)
        : BaseInitLink(name,help,o)
        , m_value(v)
    {}
};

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

protected:
    std::string m_name;
    std::string m_help;
    BaseLinkContainer * m_owner;

    static void ReleaseLinkDestroy(BaseLink* l) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
        l->m_owner = NULL;
    }
};

//share interface betwwen datalinks / signal/ listlinks
class BaseConnectableLink : public virtual ConnectableInputTask {
public:

    void addInput(BaseConnectable * ) override;

    void addOutput(BaseConnectable * ) override;

    void delInput(BaseConnectable * ) override;

    void delOutput(BaseConnectable * ) override;

protected:
    virtual void addDataInput(BaseDataContainer * l) = 0;

    virtual void addDataOutput(BaseDataContainer * l) = 0;

    virtual void delDataInput(BaseDataContainer * l = NULL) = 0;

    virtual void delDataOutput(BaseDataContainer * l = NULL) = 0;

};



/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink : public BaseLink, public BaseConnectableLink, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataLink> SPtr;
    typedef std::weak_ptr<BaseDataLink> WPtr;

    BaseDataLink(const BaseInitLink & init)
    : BaseLink(init) {}

//    virtual bool isValid() const = 0;

    virtual void getDataInputs(std::vector<core::BaseDataContainer *> &) const = 0;

    virtual void getDataOutputs(std::vector<core::BaseDataContainer *> &) const = 0;

};

class BaseDataLinkIn : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkIn> SPtr;
    typedef std::weak_ptr<BaseDataLinkIn> WPtr;

    BaseDataLinkIn(const BaseInitLink & init)
    : BaseDataLink(init) {
        init.m_owner->registerInputLink(this);
    }

    virtual ~BaseDataLinkIn() {}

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

    void notify_deleted(ConnectableDeleteNotifier * l) override {
        if (auto c = dynamic_cast<BaseConnectable*>(l))
            delInput(c);
    }

    virtual BaseDataContainer * getLinked() const = 0;

    std::shared_ptr<BaseDataLinkIn> createShared() {
        return std::shared_ptr<BaseDataLinkIn>(this,ReleaseLinkDestroy);
    }
};

class BaseDataLinkOut : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkOut> WPtr;

    BaseDataLinkOut(const BaseInitLink & init)
    : BaseDataLink(init) {
        init.m_owner->registerOutputLink(this);
    }

    virtual ~BaseDataLinkOut() {}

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

    void notify_deleted(ConnectableDeleteNotifier * l) override {
        if (auto c = dynamic_cast<BaseConnectable*>(l))
            delOutput(c);
    }

    virtual BaseDataContainer * getLinked() const = 0;

    std::shared_ptr<BaseDataLinkOut> createShared() {
        return std::shared_ptr<BaseDataLinkOut>(this,ReleaseLinkDestroy);
    }
};

class BaseDataLinkInOut : public BaseDataLink, public BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataLinkInOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkInOut> WPtr;

    //small class installed on the input signal (to get event from connected pins)
    class TaskInputsLinkOut : public TaskInputs {
    public:
        TaskInputsLinkOut(BaseDataLinkInOut*l) : m_inout_link(l) {}
        std::string getClassName() { return std::string("Forward Event => ") + m_inout_link->getOwner()->getName() + ":" + m_inout_link->getName(); }
        virtual void clearLinkFromTasks(BaseConnectable* ) {}
        virtual void install() {}
        virtual void uninstall() {}
    protected:
        BaseDataLinkInOut * m_inout_link;
    };

    BaseDataLinkInOut(const BaseInitLink & init)
    : BaseDataLink(init)
    , BaseDataContainer()
    , m_task_input(this)
    , m_link_valid(false)
    {
        init.m_owner->registerInOutputLink(this);
    }

    const std::string & getHelp() const { return m_help; }

    inline bool isLocalValid() { return hasInput() && m_link_valid; }

    virtual ~BaseDataLinkInOut() {}

    const std::string & getName() const { return m_name; }

    virtual const char * getType() { return "inout"; }

    void notify_deleted(ConnectableDeleteNotifier * l) override {
        if (auto c = dynamic_cast<BaseConnectable*>(l)) {
            delInput(c);
            delOutput(c);
        }
    }

    virtual BaseDataContainer * getLinked() const = 0;

    std::shared_ptr<BaseDataLinkInOut> createShared() {
        return std::shared_ptr<BaseDataLinkInOut>(this,ReleaseLinkDestroy);
    }

protected:
    TaskInputsLinkOut m_task_input;
    bool m_link_valid;
};

class BaseDataListInput : public BaseLink, public BaseConnectableLink, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataListInput> SPtr;
    typedef std::weak_ptr<BaseDataListInput> WPtr;

    BaseDataListInput(const BaseInitLink & init)
    : BaseLink(init) {
        init.m_owner->registerListInput(this);
    }

    virtual ~BaseDataListInput() {}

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

    void notify_deleted(ConnectableDeleteNotifier * l) override {
        if (auto c = dynamic_cast<BaseConnectable*>(l)) {
            delInput(c);
        }
    }

    virtual const char * getType() { return "list"; }

    virtual bool isConnected(BaseDataContainer * l) = 0;

    std::shared_ptr<BaseDataListInput> createShared() {
        return std::shared_ptr<BaseDataListInput>(this,ReleaseLinkDestroy);
    }
};


}
