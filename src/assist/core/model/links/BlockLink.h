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

    virtual const std::type_info& getOwnerTypeInfo() const = 0;

    virtual Iterable<BaseConnectable>::AnyIterable getConnectable() = 0;

    void setName(const std::string & name) { m_name = m_owner->makeUniqueName(name); }

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

    BaseNodeContext * getNodeContext() { return m_owner; }

private:
    BaseNodeContext * m_owner;
    InternalDataContainer m_internalData;
    std::string m_name;
};

class BaseBlockAccessorInput : public BaseBlockAccessor {
public:

    BaseBlockAccessorInput(BaseNodeContext * owner, const std::string & name)
    : BaseBlockAccessor(owner,name) {}

    Iterable<BaseConnectable>::AnyIterable getConnectable() override {
        return getInputConnectable();
    }

    virtual Iterable<BaseConnectable>::AnyIterable getInputConnectable() = 0;

};

class BaseBlockAccessorOutput : public BaseBlockAccessor {
public:

    BaseBlockAccessorOutput(BaseNodeContext * owner, const std::string & name)
    : BaseBlockAccessor(owner,name) {}

    Iterable<BaseConnectable>::AnyIterable getConnectable() override {
        return getOutputConnectable();
    }

    virtual Iterable<BaseConnectable>::AnyIterable getOutputConnectable() = 0;

};

class BlockInput : public BaseBlockAccessorInput{
public:
    BlockInput(core::BaseConnectable & c,BaseNodeContext * owner, const std::string & name)
    : BaseBlockAccessorInput(owner,name)
    , m_input(c)
    {}

    BlockInput(core::BaseConnectable & c,BaseNodeContext * owner)
    : BaseBlockAccessorInput(owner,c.getName())
    , m_input(c)
    {}

    inline core::BaseConnectable * getInput() { return &m_input; }

    const std::type_info& getOwnerTypeInfo() const override {  return m_input.getTypeInfo(); }

    Iterable<BaseConnectable>::AnyIterable getInputConnectable() override {
        return core::makeSingleIterable<BaseConnectable>(&m_input);
    }

private:
    core::BaseConnectable & m_input;
};

class BlockOutput : public BaseBlockAccessorOutput {
public:

    BlockOutput(core::BaseConnectable & c,BaseNodeContext * owner, const std::string & name)
    : BaseBlockAccessorOutput(owner,name)
    , m_output(c)
    {}

    BlockOutput(core::BaseConnectable & c,BaseNodeContext * owner)
    : BaseBlockAccessorOutput(owner,c.getName())
    , m_output(c)
    {}

    inline core::BaseConnectable * getOutput() { return &m_output; }

    const std::type_info& getOwnerTypeInfo() const override {  return m_output.getTypeInfo(); }

    Iterable<BaseConnectable>::AnyIterable getOutputConnectable() override {
        return core::makeSingleIterable<BaseConnectable>(&m_output);
    }

private:
    core::BaseConnectable & m_output;
};


class BaseMultiplexorLinkInputAccessor : public BaseBlockAccessorInput {
public:
    BaseMultiplexorLinkInputAccessor(BaseNodeContext * owner,const char * name)
    : BaseBlockAccessorInput(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s) const = 0;

    virtual void connect(BaseDataSignal * s) const = 0;

    virtual void disconnect(BaseDataSignal * s) const = 0;

};

class BaseMultiplexorLinkOutputAccessor : public BaseBlockAccessorOutput {
public:
    BaseMultiplexorLinkOutputAccessor(BaseNodeContext * owner,const char * name)
    : BaseBlockAccessorOutput(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s) const = 0;

    virtual void connect(BaseDataSignal * s) const = 0;

    virtual void disconnect(BaseDataSignal * s) const = 0;
};

class BaseMultiplexorSignalInputAccessor : public BaseBlockAccessorInput {
public:
    BaseMultiplexorSignalInputAccessor(BaseNodeContext * owner,const char * name)
    : BaseBlockAccessorInput(owner,name) {}

    virtual bool canConnect(BaseSignal * s) const = 0;

    virtual void connect(BaseSignal * s) const = 0;

    virtual void disconnect(BaseSignal * s) const = 0;
};

class BaseMultiplexorSignalOutputAccessor : public BaseBlockAccessorOutput {
public:
    BaseMultiplexorSignalOutputAccessor(BaseNodeContext * owner,const char * name)
    : BaseBlockAccessorOutput(owner,name) {}

    virtual bool canConnect(TaskInput_BaseConnectable * s) const = 0;

    virtual void connect(TaskInput_BaseConnectable * s) const = 0;

    virtual void disconnect(TaskInput_BaseConnectable * s) const = 0;
};


}
