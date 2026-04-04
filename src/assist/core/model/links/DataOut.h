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

    // BaseDataSignal * getLinked() override { return NULL; }

    // bool canConnect(BaseDataSignal * ) override { return false; }

    // void connect(BaseDataSignal * ) override {}

    // void disconnect(BaseDataSignal * ) override {}

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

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
    , m_value(init.m_value) {
        std::ostringstream ss;
        DataEvent_DefaultValue{ss} << m_value;
        m_default_value = ss.str();
    }

    DataOut(InitDataOutValue<T> && init)
    : BaseDataOut(init)
    , m_internalData(this)
    , m_value(std::move(init.m_value)) {
        std::ostringstream ss;
        DataEvent_DefaultValue{ss} << m_value;
        m_default_value = ss.str();
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~DataOut() {
        destroySentinelle();
    }


    const char * getName() const override { return BaseDataOut::getName(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getDataTypeInfo() const override { return typeid(T); }

    const std::type_info & getTypeInfo() const override { return typeid(DataOut<T>); }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    long getNbModification() const override { return this->m_modifications; }

    const void * getValueVoid() const override { return (const void*) &this->m_value; }

    void * beginEditVoid() override  { return (void*) &this->m_value; }

    void copyVoidValueFromData(BaseData * l) override {
        const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
        if (src==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getDataTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseData * l) const override {
        T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(l->beginEditVoid(),l->getDataTypeInfo());
        if (dst==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getDataTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        l->endEdit();
    }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

    std::string getDefaultValueString() const override { return m_default_value; }

    bool updateDataValid() override { return DataEvent_Validity{this} << m_value; }

    bool isLocalValid() const override { return true; }

    BaseDataSignal * getLinked() const override { return NULL; }

    void endEdit() override {
        this->m_modifications++;
        update_validity();
        signal_modification.notify_event(this);
    }

    bool canConnect(BaseDataSignal* ) const override { return false; }

    void connect(BaseDataSignal * ) override {}

    void disconnect(BaseDataSignal * ) override {}

    bool isConnected(const BaseDataSignal * ) const override { return false; }

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

private:
    InternalDataContainer m_internalData;
    T m_value;
};

}

namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

}
