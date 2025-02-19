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


class BaseInitParams {
public:
    const std::string m_name;
    const std::string m_help;
    BaseLinkContainer * m_owner;

    BaseInitParams(const std::string & name, const std::string & help, BaseLinkContainer * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};

template<class T>
class InitParamsValue : public BaseInitParams {
public:
    const T & m_value;

    InitParamsValue(const T & v, const std::string & name, const std::string & help, BaseLinkContainer * o)
    : BaseInitParams(name,help,o)
    , m_value(v)
    {}
};

template<class T>
class InitParams: public BaseInitParams {
public:
    T m_value;

    InitParams(const std::string & name, const std::string & help, BaseLinkContainer * o)
    : BaseInitParams(name,help,o)
    {}
};

/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : public BaseDataContainer {
    friend class BaseLinkContainer;
public:
    typedef std::shared_ptr<BaseParameter> SPtr;
    typedef std::weak_ptr<BaseParameter> WPtr;

    BaseParameter(const BaseInitParams & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(NULL){
        init.m_owner->registerConnectable(this);
    }

    virtual ~BaseParameter() {
        if (m_owner)
            m_owner->unregisterConnectable(this);
    }

    const std::string & getName() const { return m_name; }

    const std::string & getHelp() const override { return m_help; }

    inline BaseLinkContainer * getOwner() const { return m_owner; }

    std::shared_ptr<BaseParameter> createShared() {
        return std::shared_ptr<BaseParameter>(this,ReleaseParamDestroy);
    }

    void setOwner(BaseLinkContainer * o) {
        m_owner = o;
    }

protected:
    std::string m_name;
    const std::string m_help;
    std::string m_default_value;
    BaseLinkContainer * m_owner;

    static void ReleaseParamDestroy(BaseParameter* p) {
        //This function does nothing when the shared pointer is deleted (which may happen when the param is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the param is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
        p->m_owner = NULL;
    }
};


template<class T>
class Params : public BaseParameter {
public:
    typedef std::shared_ptr<Params<T> > SPtr;
    typedef std::weak_ptr<Params<T> > WPtr;

    Params(const InitParams<T> & init)
    : BaseParameter(init)
    , m_internalData(this)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    Params(const InitParamsValue<T> & init)
    : BaseParameter(init)
    , m_internalData(this)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }


    virtual ~Params() {
        notify_delete_to_listeners();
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


    const std::string & getName() const { return BaseParameter::getName(); }

    InternalDataContainer & internalData() override { return m_internalData; }

	virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    void endEdit() override {
        this->m_modifications++;

        if (DataEvent_Validity(this) << this->m_value) this->validate();
        else this->invalidate();

        this->signal_modification.notify_event(this);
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

    std::string getDefaultValueString() const override { return m_default_value; }

private:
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
