#pragma once

#include <string>
#include <iostream>
#include <typeinfo>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <memory>

#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseLinks.h>

namespace assist::core {

class BaseBlockAccessor : public core::BaseConnectable {
public:

    BaseBlockAccessor(BaseNodeContext * owner, const std::string & name)
    : m_owner(owner)
    , m_internalData(this) {
        setName(name);
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~BaseBlockAccessor() {
        destroySentinelle();
    }

    const char * getName() const { return m_name.c_str(); }

    const char * getHelp() const { return "Accessor to block input (either in/out or multiplexors)"; }

    const std::type_info& getTypeInfo() const { return typeid(*this); }

    InternalDataContainer & internalData() { return m_internalData; }

    const std::string getOwnerPath() const { return m_owner->getPath(getName()); }

    virtual const std::type_info& getOwnerTypeInfo() const = 0;

    void setName(const std::string & name) { m_name = m_owner->makeUniqueName(name); }

    virtual Iterable<BaseConnectable>::AnyIterable getConnectable() = 0;

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

private:
    BaseNodeContext * m_owner;
    InternalDataContainer m_internalData;
    std::string m_name;
};

class BlockInput : public BaseBlockAccessor{
public:
    BlockInput(core::BaseConnectable & c,BaseNodeContext * owner, const std::string & name)
    : BaseBlockAccessor(owner,name)
    , m_input(c)
    {}

    inline core::BaseConnectable * getInput() { return &m_input; }

    const std::type_info& getOwnerTypeInfo() const override {  return m_input.getTypeInfo(); }

    Iterable<BaseConnectable>::AnyIterable getConnectable() override {
        return core::makeSingleIterable<BaseConnectable>(&m_input);
    }

private:
    core::BaseConnectable & m_input;
};

class BlockOutput : public BaseBlockAccessor {
public:

    BlockOutput(core::BaseConnectable & c,BaseNodeContext * owner, const std::string & name)
    : BaseBlockAccessor(owner,name)
    , m_output(c)
    {}

    inline core::BaseConnectable * getOutput() { return &m_output; }

    const std::type_info& getOwnerTypeInfo() const override {  return m_output.getTypeInfo(); }

    Iterable<BaseConnectable>::AnyIterable getConnectable() override {
        return core::makeSingleIterable<BaseConnectable>(&m_output);
    }

private:
    core::BaseConnectable & m_output;
};


class BaseMultiplexorLinkInputAccessor : public BaseBlockAccessor {
public:
    BaseMultiplexorLinkInputAccessor(BaseNodeContext * owner,const char * name)
    : BaseBlockAccessor(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s) const = 0;

    virtual void connect(BaseDataSignal * s) const = 0;

    virtual void disconnect(BaseDataSignal * s) const = 0;

};

class BaseMultiplexorLinkOutputAccessor : public BaseBlockAccessor {
public:
    BaseMultiplexorLinkOutputAccessor(BaseNodeContext * owner,const char * name)
    : BaseBlockAccessor(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s) const = 0;

    virtual void connect(BaseDataSignal * s) const = 0;

    virtual void disconnect(BaseDataSignal * s) const = 0;
};

class BaseMultiplexorSignalInputAccessor : public BaseBlockAccessor {
public:
    BaseMultiplexorSignalInputAccessor(BaseNodeContext * owner,const char * name)
    : BaseBlockAccessor(owner,name) {}

    virtual bool canConnect(BaseSignal * s) const = 0;

    virtual void connect(BaseSignal * s) const = 0;

    virtual void disconnect(BaseSignal * s) const = 0;
};

class BaseMultiplexorSignalOutputAccessor : public BaseBlockAccessor {
public:
    BaseMultiplexorSignalOutputAccessor(BaseNodeContext * owner,const char * name)
    : BaseBlockAccessor(owner,name) {}

    virtual bool canConnect(TaskInput_BaseConnectable * s) const = 0;

    virtual void connect(TaskInput_BaseConnectable * s) const = 0;

    virtual void disconnect(TaskInput_BaseConnectable * s) const = 0;
};

}
