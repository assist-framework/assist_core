#pragma once

#include <string>
#include <iostream>
#include <typeinfo>
#include <cmath>
#include <iostream>
#include <sstream>

#include <assist/core/model/BaseLinks.h>

namespace assist::core {

class BaseDataOut : public BaseDataSignal {
    friend class BaseLinkContainer;
public:
    BaseDataOut(const BaseInitDataOut & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner){
        m_owner->registerDataOut(this);
    }

    virtual ~BaseDataOut() {
        m_owner->unregisterDataOut(this);
    }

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
    DataOut(const InitDataOutDefault<T> & init)
    : BaseDataOut(init)
    , m_internalData(this)
    , m_value(init.m_value)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();

        m_deallocator.add_delete_callback(this,[this]() {
            clear_input_output();
        });
    }

    DataOut(const InitDataOutValue<T> & init)
    : BaseDataOut(init)
    , m_internalData(this)
    , m_value(init.m_value)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();

        m_deallocator.add_delete_callback(this,[this]() {
            clear_input_output();
        });
    }

    bool canAddInput(BaseConnectable * ) override { return false; }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addInput(BaseConnectable * ) override {}

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * l) override { doDelInput(l); }

    void delOutput(BaseConnectable * l) override { doDelOutput(l); }

    bool hasInput() const override { return false; }

    bool hasOutput() const override { return false; }

    const char * getName() const override { return BaseDataOut::getName(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    virtual const std::type_info & getTypeInfo() const override { return typeid(T); }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    long getNbModification() const override { return this->m_modifications; }

    const void * getValueVoid() const override { return (const void*) &this->m_value; }

    void * beginEditVoid() override  { return (void*) &this->m_value; }

    void copyVoidValueFromData(BaseData * l) override {
        const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (src==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseData * l) const override {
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

    Allocator * allocator() override { return &m_deallocator; }

private:
    InternalDataContainer m_internalData;
    T m_value;

    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

}

namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

}
