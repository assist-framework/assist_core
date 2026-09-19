#pragma once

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

    virtual bool isValid() const = 0;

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
        m_owner->registerInputLink(this);
    }

    ~BaseDataLinkIn() override {
        m_owner->unregisterInputLink(this);
    }

    inline bool isConnected(const BaseDataSignal * s) const { return getLinked() == s; }

    virtual BaseDataSignal * getLinked() const = 0;

    virtual bool canConnect(BaseDataSignal * , std::stringstream* err = nullptr) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    virtual const std::type_info& getDataTypeInfo() const = 0;

    bool isConnected() const override { return getLinked() != NULL; }

    bool isValid() const override { return getLinked() ? getLinked()->isValid() : false; }

    Iterable<BaseConnectable> connectedTo() const override {
        if (getLinked()) return makeSingleIterable<BaseConnectable>(getLinked());
        else return makeEmptyIterable<BaseConnectable>();
    }

    bool isInputConnectable() const override { return true; }

    bool isOutputConnectable() const override { return false; }
};

class BaseDataLinkOut : public BaseLink {
public:
    BaseDataLinkOut(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerOutputLink(this);
    }

    ~BaseDataLinkOut() override {
        m_owner->unregisterOutputLink(this);
    }

    const char * getHelp() const override { return m_help; }

    const char * getName() const override { return m_name; }

    virtual BaseDataSignal * getLinked() const = 0;

    inline bool isConnected(const BaseDataSignal * s) const { return getLinked() == s; }

    virtual bool canConnect(BaseDataSignal * , std::stringstream* err = nullptr) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    virtual const std::type_info& getDataTypeInfo() const = 0;

    bool isConnected() const override { return getLinked() != NULL; }

    bool isValid() const override { return getLinked() ? getLinked()->isValid() : false; }

    Iterable<BaseConnectable> connectedTo() const override {
        if (getLinked()) return makeSingleIterable<BaseConnectable>(getLinked());
        else return makeEmptyIterable<BaseConnectable>();
    }

    bool isInputConnectable() const override { return false; }

    bool isOutputConnectable() const override { return true; }

};

class BaseDataLinkInOut : public virtual BaseLink, public virtual BaseDataSignal {
public:
    BaseDataLinkInOut(const BaseInitLink & init)
    : BaseLink(init)
    , m_link_valid(false) {
        m_owner->registerInOutputLink(this);
    }

    ~BaseDataLinkInOut() override {
        m_owner->unregisterInOutputLink(this);
    }

    const char * getHelp() const override { return m_help; }

    const char * getName() const override { return m_name; }

    bool isConnected() const override { return true; } //always valid as we have internal data

    bool isValid() const override { return getLinked() ? getLinked()->isValid() : BaseData::isValid(); }

    bool isConnected(const BaseDataSignal * l) const override = 0;

protected:

    bool m_link_valid;
};

class BaseDataListInput : public BaseLink {
public:
    BaseDataListInput(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerListInput(this);
    }

    ~BaseDataListInput() override {
        m_owner->unregisterListInput(this);
    }

    virtual const std::vector<BaseDataSignal*> & getLinked() const = 0;

    virtual bool isConnected(const BaseDataSignal * l) const = 0;

    virtual bool canConnect(BaseDataSignal * , std::stringstream* err = nullptr) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    virtual const std::type_info& getDataTypeInfo() const = 0;

    bool isConnected() const override { return getLinked().size(); }

    bool isValid() const override {
        if (getLinked().empty()) return false;

        for (unsigned i=0;i<getLinked().size();i++) {
            if (! getLinked()[i]->isValid()) return false;
        }
        return true;
    }

    Iterable<BaseConnectable> connectedTo() const override {
        return makeContainerIterable<BaseConnectable>(getLinked());
    }

    bool isInputConnectable() const override { return true; }

    bool isOutputConnectable() const override { return false; }

};


class BaseDataListOutput : public BaseLink {
public:
    BaseDataListOutput(const BaseInitLink & init)
    : BaseLink(init) {
        m_owner->registerListOutput(this);
    }

    ~BaseDataListOutput() override {
        m_owner->registerListOutput(this);
    }

    virtual const std::vector<BaseDataSignal*> & getLinked() const = 0;

    virtual bool isConnected(const BaseDataSignal * l) const = 0;

    virtual bool canConnect(BaseDataSignal * , std::stringstream* err = nullptr) const = 0;

    virtual void connect(BaseDataSignal * ) = 0;

    virtual void disconnect(BaseDataSignal * )  = 0;

    virtual const std::type_info& getDataTypeInfo() const = 0;

    bool isConnected() const override { return getLinked().size(); }

    bool isValid() const override {
        if (getLinked().empty()) return false;

        for (unsigned i=0;i<getLinked().size();i++) {
            if (! getLinked()[i]->isValid()) return false;
        }
        return true;
    }

    Iterable<BaseConnectable> connectedTo() const override {
        return makeContainerIterable<BaseConnectable>(getLinked());
    }

    bool isInputConnectable() const override { return false; }

    bool isOutputConnectable() const override { return true; }


};


}
