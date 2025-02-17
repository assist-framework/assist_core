#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/InternalData.h>

namespace assist::core {


/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : public BaseDataContainer {
    friend class ParametricContainer;
public:
    typedef std::shared_ptr<BaseParameter> SPtr;
    typedef std::weak_ptr<BaseParameter> WPtr;



    BaseParameter(const BaseInitParams & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(NULL){
        setOwner(init.m_owner);
    }

    virtual ~BaseParameter();

    void setOwner(ParametricContainer * owner) ;

    const std::string & getName() const { return m_name; }

    const std::string & getHelp() const override { return m_help; }

    inline ParametricContainer * getOwner() const { return m_owner; }

    virtual void save(core::helper::TreeElement::SPtr component) const {
        if (hasFlag(NO_SAVE)) return;
        if (getNbModification() == 0) return;
        std::string value = getValueString();
        if (value == m_default_value) return;

        component->setAttribute(getName(), value);
    }

protected:
    std::string m_name;
    const std::string m_help;
    std::string m_default_value;
    ParametricContainer * m_owner;

};


template<class T>
class Params : public BaseParameter {
public:
    typedef std::shared_ptr<Params<T> > SPtr;
    typedef std::weak_ptr<Params<T> > WPtr;

    typedef InitParams<T> TInitParams;
    typedef InitParamsValue<T> TInitParamsValue;

    Params(const TInitParams & init)
    : BaseParameter(init)
    , m_internalData(this)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    Params(const TInitParamsValue & init)
    : BaseParameter(init)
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

    void getInputs(std::vector<BaseConnectable *> & ) const override {}

    void getOutputs(std::vector<BaseConnectable *> & ) const override {}

    bool hasInput() const override { return false; }

    bool hasOutput() const override { return false; }

    virtual ~Params() {
        notify_delete_to_listeners();
    }

    const std::string & getName() const { return BaseParameter::getName(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

	virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    void endEdit() override {
        this->m_modifications++;

        if (DataEvent_Validity(this) << this->m_value) this->validate();
        else this->invalidate();

        this->signal_modification.notify_event(this);

        for (unsigned i=0;i<m_callbacks.size();i++) {
            m_callbacks[i]();
        }
    }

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

private:
    std::vector<std::function<void()> > m_callbacks;
    InternalDataContainer m_internalData;
    T m_value;
    long m_modifications;
};

template<>
inline std::string Params<std::string>::getValueString() const {
    return getValue();
}

template<>
inline void Params<std::string>::setValueString(const char * v) {
    beginEdit() = std::string(v);
    endEdit();
}
}

namespace assist {

template<class T>
using Params=core::Params<T>;

}
