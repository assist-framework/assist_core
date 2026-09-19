#pragma once

#include <string>
#include <iostream>
#include <typeinfo>
#include <cmath>
#include <iostream>
#include <sstream>

#include <assist/core/model/BaseLinks.h>

namespace assist::core {

class BaseDataOut : public virtual BaseDataSignal {
    friend class BaseLinkContainer;
public:
    BaseDataOut(const BaseInitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner)
    {
        m_owner->registerDataOut(this);
    }

    ~BaseDataOut() override {
        m_owner->unregisterDataOut(this);
    }

    const char * getName() const override { return m_name; }

    const char * getHelp() const override { return m_help; }

    inline BaseLinkContainer * getOwner() const { return m_owner; }

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

protected:
    const char * m_name;
    const char * m_help;
    std::string m_default_value;
    BaseLinkContainer * m_owner;
};

template<class T>
class DataOut : public virtual BaseDataOut, public virtual DataValueString<T> {
public:
    DataOut(const InitLinkDefault<T> & init)
    : BaseDataOut(init)
    , DataValueString<T>(to_string_safe<T>())
    {
        init_safe(this,this->getValue());
    }

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    DataOut(InitLinkValue<T> && init)
    : BaseDataOut(init)
    , DataValueString<T>(to_string_safe(init.m_value))
    , m_value(std::move(init.m_value)) {
        init_safe(this,this->getValue());
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~DataOut() override { DataOut::destroySentinelle(); }

    const char * getName() const override { return BaseDataOut::getName(); }

    const std::type_info & getDataTypeInfo() const override { return typeid(T); }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    long getNbModification() const override { return this->m_modifications; }

    const void * getValueVoid() const override { return (const void*) &this->m_value; }

    void * beginEditVoid() override  { return (void*) &this->m_value; }

    void copyVoidValueFromData(BaseData * l) override {
        if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
            const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
            if (src==NULL) {
                std::cerr << "Cannot cast type " << getDataTypeInfo()
                          << " to " << l->getDataTypeInfo() << std::endl;
                return;
            }

            beginEdit() = *src;
            endEdit();
        } else {
            std::cerr << "Error copy operator is not defined for " << typeid(T) << std::endl;
        }
    }

    void copyVoidValueToData(BaseData * l) const override {
        if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
            T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(l->beginEditVoid(),l->getDataTypeInfo());
            if (dst==NULL) {
                std::cerr << "Cannot cast type " << getDataTypeInfo()
                          << " to " << l->getDataTypeInfo() << std::endl;
                return;
            }

            *dst = getValue();
            l->endEdit();
        } else {
            std::cerr << "Error copy operator is not defined for " << typeid(T) << std::endl;
        }
    }

    bool updateDataValid() override { return is_validity_safe(this,getValue()); }

    bool isLocalValid() const override { return true; }

    BaseDataSignal * getLinked() const override { return NULL; }

    void endEdit() override {
        this->m_modifications++;
        update_validity();
        signal_modification.notify_event(this);
    }

    bool canConnect(BaseDataSignal*, std::stringstream* err = nullptr) const override {
        if (err) *err << "Connection failed: this signal does not accept connections.";
        return false;
    }

    void connect(BaseDataSignal * ) override {}

    void disconnect(BaseDataSignal * ) override {}

    bool isConnected(const BaseDataSignal * ) const override { return false; }

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

private:
    T m_value;

    const T * internal_value() const override { return &m_value; }

    T * internal_value() override { return &m_value; }

};




class BaseDataIn : public virtual BaseDataSignal {
    friend class BaseLinkContainer;
public:
    BaseDataIn(const BaseInitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner)
    {
        m_owner->registerDataIn(this);
    }

    ~BaseDataIn() override {
        m_owner->unregisterDataIn(this);
    }

    const char * getName() const override { return m_name; }

    const char * getHelp() const override { return m_help; }

    inline BaseLinkContainer * getOwner() const { return m_owner; }

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

protected:
    const char * m_name;
    const char * m_help;
    std::string m_default_value;
    BaseLinkContainer * m_owner;
};

template<class T>
class DataIn : public virtual BaseDataIn, public virtual DataValueString<T> {
public:
    DataIn(const InitLinkDefault<T> & init)
    : BaseDataIn(init)
    , DataValueString<T>(to_string_safe<T>())
    {
        init_safe(this,this->getValue());
    }

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    DataIn(InitLinkValue<T> && init)
    : BaseDataIn(init)
    , DataValueString<T>(to_string_safe(init.m_value))
    , m_value(std::move(init.m_value))
    {
        init_safe(this,this->getValue());
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~DataIn() override { DataIn::destroySentinelle(); }

    const char * getName() const override { return BaseDataIn::getName(); }

    const std::type_info & getDataTypeInfo() const override { return typeid(T); }

    inline T & beginEdit() { return this->m_value; }

    inline const T & getValue() const { return this->m_value; }

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    long getNbModification() const override { return this->m_modifications; }

    const void * getValueVoid() const override { return (const void*) &this->m_value; }

    void * beginEditVoid() override  { return (void*) &this->m_value; }

    void copyVoidValueFromData(BaseData * l) override {
        if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
            const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
            if (src==NULL) {
                std::cerr << "Cannot cast type " << getDataTypeInfo()
                          << " to " << l->getDataTypeInfo() << std::endl;
                return;
            }

            beginEdit() = *src;
            endEdit();
        } else {
            std::cerr << "Error copy operator is not defined for " << typeid(T) << std::endl;
        }
    }

    void copyVoidValueToData(BaseData * l) const override {
        if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
            T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(l->beginEditVoid(),l->getDataTypeInfo());
            if (dst==NULL) {
                std::cerr << "Cannot cast type " << getDataTypeInfo()
                          << " to " << l->getDataTypeInfo() << std::endl;
                return;
            }

            *dst = getValue();
            l->endEdit();
        } else {
            std::cerr << "Error copy operator is not defined for " << typeid(T) << std::endl;
        }
    }

    bool updateDataValid() override { return is_validity_safe(this,getValue()); }

    bool isLocalValid() const override { return true; }

    BaseDataSignal * getLinked() const override { return NULL; }

    void endEdit() override {
        this->m_modifications++;
        update_validity();
        signal_modification.notify_event(this);
    }

    bool canConnect(BaseDataSignal*, std::stringstream* err = nullptr) const override {
        if (err) *err << "Connection failed: this signal does not accept connections.";
        return false;
    }

    void connect(BaseDataSignal * ) override {}

    void disconnect(BaseDataSignal * ) override {}

    bool isConnected(const BaseDataSignal * ) const override { return false; }

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

private:
    T m_value;

    const T * internal_value() const override { return &m_value; }

    T * internal_value() override { return &m_value; }

};

}

namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

template<class T>
using DataIn=core::DataIn<T>;

}
