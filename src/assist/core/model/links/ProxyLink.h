#pragma once

#include <string>
#include <iostream>
#include <typeinfo>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <memory>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {


class BaseProxy : public InternalDataOwner {
public:
    BaseProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name)
    : m_owner(owner)
    , m_connectable(c)
    , m_internalData(this)
    , m_multiplex(NULL) {
        setName(name);
    }

    const char * getName() const { return m_name.c_str(); }

    const char * getHelp() const { return "Accessor to internal pin (either in/out or multiplexors)"; }

    const std::type_info& getTypeInfo() const { return typeid(*this); }

    InternalDataContainer & internalData() { return m_internalData; }

    void setName(const std::string & name) { m_name = m_owner->makeUniqueProxyName(name); }

    inline BaseNodeContext * getNodeContext() { return m_owner; }

    inline BaseConnectable* getConnectable() { return m_connectable; }

    bool isMultiplex() { return m_multiplex != NULL; }

    void setMultiplex(const BaseMultiplexProxy * m) { m_multiplex = m; }

protected:
    std::string m_name;
    BaseNodeContext * m_owner;
    core::BaseConnectable * m_connectable;
    InternalDataContainer m_internalData;
    const BaseMultiplexProxy * m_multiplex;

    void unExportInput() { getConnectable()->unExportInput(m_owner); }

    void unExportOutput() { getConnectable()->unExportOutput(m_owner); }
};

class InputProxy : public BaseProxy {
public:
    InputProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name)
    : BaseProxy(c, owner, name) {}

    void unExport() { unExportInput(); }
};

class OutputProxy : public BaseProxy {
public:
    OutputProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name)
    : BaseProxy(c, owner,name) {}

    void unExport() { unExportOutput(); }
};

class BaseMultiplexProxy : public core::BaseConnectable {
public:

    BaseMultiplexProxy(BaseNodeContext * owner, const std::string & name)
    : m_owner(owner)
    , m_internalData(this) {
        setName(name);
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~BaseMultiplexProxy() {
        destroySentinelle();
    }

    const char * getName() const { return m_name.c_str(); }

    const char * getHelp() const { return "Accessor to internal pin (either in/out or multiplexors)"; }

    const std::type_info& getTypeInfo() const { return typeid(*this); }

    InternalDataContainer & internalData() { return m_internalData; }

    virtual const std::type_info& getOwnerTypeInfo() const = 0;

    void setName(const std::string & name) { m_name = m_owner->makeUniqueName(name); }

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

    BaseNodeContext * getNodeContext() const { return m_owner; }

    void unexport() {}

private:
    BaseNodeContext * m_owner;
    InternalDataContainer m_internalData;
    std::string m_name;
};

class BaseMultiplexAccessorInput : public BaseMultiplexProxy {
public:

    BaseMultiplexAccessorInput(BaseNodeContext * owner, const std::string & name)
    : BaseMultiplexProxy(owner,name) {}

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

};

class BaseMultiplexAccessorOutput : public BaseMultiplexProxy {
public:

    BaseMultiplexAccessorOutput(BaseNodeContext * owner, const std::string & name)
    : BaseMultiplexProxy(owner,name) {}

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }
};

class BaseMultiplexorLinkInputAccessor : public BaseMultiplexAccessorInput {
public:
    BaseMultiplexorLinkInputAccessor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorInput(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s) const = 0;
    virtual void connect(BaseDataSignal * s) const = 0;
    virtual void disconnect(BaseDataSignal * s) const = 0;

    virtual bool canMultiplex(BaseDataSignal * s) const = 0;
    virtual bool isMultiplexed(BaseDataSignal * s) const = 0;
    virtual void addMultiplex(BaseDataSignal * s) const = 0;
    virtual void delMultiplex(BaseDataSignal * s) const = 0;

    virtual bool canMultiplex(BaseDataLinkIn* s) const = 0;
    virtual bool isMultiplexed(BaseDataLinkIn* s) const = 0;
    virtual void addMultiplex(BaseDataLinkIn* s) const = 0;
    virtual void delMultiplex(BaseDataLinkIn* s) const = 0;

    virtual bool canMultiplex(BaseDataListInput* s) const = 0;
    virtual bool isMultiplexed(BaseDataListInput* s) const = 0;
    virtual void addMultiplex(BaseDataListInput* s) const = 0;
    virtual void delMultiplex(BaseDataListInput* s) const = 0;

};

class BaseMultiplexorLinkOutputAccessor : public BaseMultiplexAccessorOutput {
public:
    BaseMultiplexorLinkOutputAccessor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorOutput(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s) const = 0;
    virtual void connect(BaseDataSignal * s) const = 0;
    virtual void disconnect(BaseDataSignal * s) const = 0;

    virtual bool canMultiplex(BaseDataLinkOut * s) const = 0;
    virtual bool isMultiplexed(BaseDataLinkOut * s) const = 0;
    virtual void addMultiplex(BaseDataLinkOut * s) const = 0;
    virtual void delMultiplex(BaseDataLinkOut * s) const = 0;

};

class BaseMultiplexorSignalInputAccessor : public BaseMultiplexAccessorInput {
public:
    BaseMultiplexorSignalInputAccessor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorInput(owner,name) {}

    virtual bool canConnect(BaseSignal * s) const = 0;
    virtual void connect(BaseSignal * s) const = 0;
    virtual void disconnect(BaseSignal * s) const = 0;

    virtual bool canMultiplex(TaskInput_BaseConnectable * s) const = 0;
    virtual bool isMultiplexed(TaskInput_BaseConnectable * s) const = 0;
    virtual void addMultiplex(TaskInput_BaseConnectable * s) const = 0;
    virtual void delMultiplex(TaskInput_BaseConnectable * s) const = 0;

};

class BaseMultiplexorSignalOutputAccessor : public BaseMultiplexAccessorOutput {
public:
    BaseMultiplexorSignalOutputAccessor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorOutput(owner,name) {}

    virtual bool canConnect(TaskInput_BaseConnectable * s) const = 0;
    virtual void connect(TaskInput_BaseConnectable * s) const = 0;
    virtual void disconnect(TaskInput_BaseConnectable * s) const = 0;

    virtual bool canMultiplex(BaseSignalOut * s) const = 0;
    virtual bool isMultiplexed(BaseSignalOut * s) const = 0;
    virtual void addMultiplex(BaseSignalOut * s) const = 0;
    virtual void delMultiplex(BaseSignalOut * s) const = 0;

};


}
