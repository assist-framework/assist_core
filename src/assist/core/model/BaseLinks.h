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

    void setLinkOwner(BaseLinkContainer * o) { m_owner = o; }

    virtual bool isConnected() const = 0;

    virtual bool isValid() = 0;

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

protected:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;
};

class BaseDataLinkIn : public BaseLink {
public:


    BaseDataLinkIn(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerLink(this);
    }

    virtual ~BaseDataLinkIn() {
        m_owner->unregisterLink(this);
    }

    inline bool isConnected(const BaseDataSignal * s) const { return getLinked() == s; }

    virtual BaseDataSignal * getLinked() const = 0;

    virtual bool canConnect(BaseDataSignal * , std::stringstream* err = nullptr) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    bool isConnected() const override { return getLinked() != NULL; }

    bool isValid() override { return getLinked() ? getLinked()->isValid() : false; }

    Iterable<BaseConnectable> connectedTo() const override {
        if (getLinked()) return makeSingleIterable<BaseConnectable>(getLinked());
        else return makeEmptyIterable<BaseConnectable>();
    }

    bool canExportInput(std::stringstream* = nullptr) const { return true; }

    bool canExportOutput(std::stringstream* err = nullptr) const {
        if (err) *err << "Export output failed: BaseDataLinkIn cannot export output proxy.";
        return false;
    }
};

class BaseDataLinkOut : public BaseLink {
public:
    BaseDataLinkOut(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerLink(this);
    }

    virtual ~BaseDataLinkOut() {
        m_owner->unregisterLink(this);
    }

    const char * getHelp() const override { return m_help; }

    const char * getName() const override { return m_name; }

    virtual BaseDataSignal * getLinked() const = 0;

    inline bool isConnected(const BaseDataSignal * s) const { return getLinked() == s; }

    virtual bool canConnect(BaseDataSignal * , std::stringstream* err = nullptr) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    bool isConnected() const override { return getLinked() != NULL; }

    bool isValid() override { return getLinked() ? getLinked()->isValid() : false; }

    Iterable<BaseConnectable> connectedTo() const override {
        if (getLinked()) return makeSingleIterable<BaseConnectable>(getLinked());
        else return makeEmptyIterable<BaseConnectable>();
    }

    bool canExportInput(std::stringstream* err = nullptr) const {
        if (err) *err << "Export input failed: BaseDataLinkOut cannot export input proxy.";
        return false;
    }

    bool canExportOutput(std::stringstream* = nullptr) const { return true; }

};

class BaseDataLinkInOut : public virtual BaseLink, public virtual BaseDataSignal {
public:
    BaseDataLinkInOut(const BaseInitLink & init)
    : BaseLink(init)
    , m_link_valid(false) {
        m_owner->registerLink(this);
    }

    virtual ~BaseDataLinkInOut() {
        m_owner->unregisterLink(this);
    }

    const char * getHelp() const override { return m_help; }

    const char * getName() const override { return m_name; }

    bool isConnected() const override { return true; } //always valid as we have internal data

    bool isValid() override { return getLinked() ? getLinked()->isValid() : BaseData::isValid(); }

    virtual bool isConnected(const BaseDataSignal * l) const = 0;

protected:

    bool m_link_valid;
};

class BaseDataListInput : public BaseLink {
public:
    BaseDataListInput(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerLink(this);
    }

    virtual ~BaseDataListInput() {
        m_owner->unregisterLink(this);
    }

    virtual const std::vector<BaseDataSignal*> & getLinked() const = 0;

    virtual bool isConnected(const BaseDataSignal * l) const = 0;

    virtual bool canConnect(BaseDataSignal * , std::stringstream* err = nullptr) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    bool isConnected() const override { return getLinked().size(); }

    bool isValid() override {
        if (getLinked().empty()) return false;

        for (unsigned i=0;i<getLinked().size();i++) {
            if (! getLinked()[i]->isValid()) return false;
        }
        return true;
    }

    Iterable<BaseConnectable> connectedTo() const override {
        return makeContainerIterable<BaseConnectable>(getLinked());
    }

    bool canExportInput(std::stringstream* = nullptr) const { return true; }

    bool canExportOutput(std::stringstream* err = nullptr) const {
        if (err) *err << "Export output failed: BaseDataListInput cannot export output proxy.";
        return false;
    }


};




}
