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
class BaseLink : public virtual InternalDataOwner, public virtual BaseConnectable {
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

    //for link we can kno if it is connected or not with this function
    virtual bool isConnected() const = 0;

    //for link we can kno if it is connected or not with this function
    virtual bool isValid() const = 0;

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

//    void add_input_on_event(const std::type_info & type, BaseLocalTask* t) {
//        if (getLinked()) {
//            getLinked()->add_input_on_event(type,t);
//        }
//    }

//    void del_input_on_event(const std::type_info & type, BaseLocalTask* t) {
//        if (getLinked()) {
//            getLinked()->del_input_on_event(type,t);
//        }
//    }

//    void add_requirement_on_event(const std::type_info & type, BaseLocalTask* t) {
//        if (getLinked()) {
//            getLinked()->add_requirement_on_event(type,t);
//        }
//    }

//    void del_requirement_on_event(const std::type_info & type, BaseLocalTask* t) {
//        if (getLinked()) {
//            getLinked()->del_requirement_on_event(type,t);
//        }
//    }


    virtual BaseDataSignal * getLinked() const = 0;

    virtual bool canConnect(BaseDataSignal * ) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    bool isConnected() const override { return getLinked() != NULL; }

    bool isValid() const override { return getLinked() ? getLinked()->isValid() : false; }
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

    virtual BaseDataSignal * getLinked() const = 0;

    virtual bool canConnect(BaseDataSignal * ) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    bool isConnected() const override { return getLinked() != NULL; }

    bool isValid() const override { return getLinked() ? getLinked()->isValid() : false; }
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

    inline bool isLocalValid() { return getLinked() && m_link_valid; }

    const char * getName() const override { return m_name; }

    virtual BaseData * getLinked() const = 0;
    
    virtual bool canConnect(BaseDataSignal * ) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    bool isConnected() const override { return true; } //always valid as we have internal data

    bool isValid() const override { return getLinked() ? getLinked()->isValid() : BaseData::isValid(); }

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

//    void add_input_on_event(const std::type_info & type, BaseLocalTask* t) override {
//        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
//            (*it)->add_input_on_event(type,t);
//        }
//    }

//    void del_input_on_event(const std::type_info & type, BaseLocalTask* t) override {
//        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
//            (*it)->del_input_on_event(type,t);
//        }
//    }

//    void add_requirement_on_event(const std::type_info & type, BaseLocalTask* t) override {
//        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
//            (*it)->add_requirement_on_event(type,t);
//        }
//    }

//    void del_requirement_on_event(const std::type_info & type, BaseLocalTask* t) override {
//        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
//            (*it)->del_requirement_on_event(type,t);
//        }
//    }


    virtual const std::vector<BaseDataSignal*> & getLinked() const = 0;

    virtual bool isConnected(BaseDataSignal * l) = 0;

    virtual bool canConnect(BaseDataSignal * ) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    bool isConnected() const override { return getLinked().size(); }


    bool isValid() const override {
        if (getLinked().empty()) return false;

        for (unsigned i=0;i<getLinked().size();i++) {
            if (! getLinked()[i]->isValid()) return false;
        }
        return true;
    }
};


}
