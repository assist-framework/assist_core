#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/Allocator.h>

namespace assist::core {



template<class T>
class Params : public BaseParams {
    friend class ObjectFactory;

public:
    Params(const InitParamsDefault<T> & init)
    : m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_internalData(this)
    {
        m_owner->registerParam(this);

        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    Params(const InitParamsValue<T> & init)
    : m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_internalData(this)
    , m_value(init.m_value)
    {
        m_owner->registerParam(this);

        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    virtual ~Params() {
        m_owner->unregisterParam(this);
    }

    const char * getName() const override { return m_name; }

    const char * getHelp() const override { return m_help; }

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

    bool updateDataValid() override {
        return DataEvent_Validity(this) << m_value;
    }

    void update_validity() override {
        updateDataValid();
    }

    Allocator * allocator() override { return &m_deallocator; }

    const std::string getOwnerPath() const override {
        return "";//m_owner->getPath();
    }

private:
    ParamsContainer * m_owner;
    const char * m_name;
    const char * m_help;
    InternalDataContainer m_internalData;
    T m_value;
    std::string m_default_value;

    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};


}


namespace assist {

template<class T>
using Params=core::Params<T>;

}
