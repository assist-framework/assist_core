#pragma once

#include <string>
#include <iostream>
#include <typeinfo>
#include <cmath>
#include <iostream>
#include <sstream>
#include <memory>

#include <assist/core/model/BaseLinks.h>

namespace assist::core {

class BaseDataOut : public BaseDataContainer {
    friend class BaseLinkContainer;
public:
    typedef std::shared_ptr<BaseDataOut> SPtr;
    typedef std::weak_ptr<BaseDataOut> WPtr;

    BaseDataOut(const BaseInitDataOut & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner){}

    const char * getName() const override { return m_name; }

    const char * getHelp() const override { return m_help; }

    inline BaseLinkContainer * getOwner() const { return m_owner; }

    const std::string getOwnerPath() const override {
        return m_owner->getPath();
    }

protected:
    const char * m_name;
    const char * m_help;
    std::string m_default_value;
    BaseLinkContainer * m_owner;
};

template<class T>
class DataOut : public BaseDataOut {
public:
    typedef std::shared_ptr<DataOut<T> > SPtr;
    typedef std::weak_ptr<DataOut<T> > WPtr;

    DataOut(const InitDataOut<T> & init)
    : BaseDataOut(init)
    , m_allocator(BaseAllocator::create_DataOut(init.m_owner,this))
    , m_internalData(this)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    DataOut(const InitDataOutValue<T> & init)
    : BaseDataOut(init)
    , m_allocator(BaseAllocator::create_DataOut(init.m_owner,this))
    , m_internalData(this)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    bool canAddInput(BaseConnectable * ) override { return false; }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addInput(BaseConnectable * ) override {}

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * ) override {}

    void delOutput(BaseConnectable * ) override {}

    bool hasInput() const override { return false; }

    bool hasOutput() const override { return false; }

    const char * getName() const override { return BaseDataOut::getName(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    virtual const std::type_info & getTypeInfo() const override { return typeid(T); }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    void endEdit() override {
        this->m_modifications++;
        update_validity();
        this->signal_modification.notify_event(this);
    }

    long getNbModification() const override { return this->m_modifications; }

    const void * getValueVoid() const override { return (const void*) &this->m_value; }

    void * beginEditVoid() override  { return (void*) &this->m_value; }

    void copyVoidValueFromData(BaseParams * l) override {
        const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (src==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseParams * l) const override {
        T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(l->beginEditVoid(),l->getTypeInfo());
        if (dst==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        l->endEdit();
    }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    virtual std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    virtual void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

    std::string getDefaultValueString() const override { return m_default_value; }

    bool updateDataValid() override { return DataEvent_Validity(this) << m_value; }

private:
    BaseAllocator::UPtr m_allocator;
    InternalDataContainer m_internalData;
    T m_value;
    long m_modifications;

    const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
};

}

namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

}
