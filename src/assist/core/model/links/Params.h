#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/Allocator.h>

namespace assist::core {

template<class T>
class Params : public BaseData {
    friend class ObjectFactory;
public:
    typedef std::shared_ptr<Params<T> > SPtr;
    typedef std::weak_ptr<Params<T> > WPtr;

    Params(const InitParamsDefault<T> & init)
        : m_allocator(BaseAllocator::create_Params(init.m_owner,this))
        , m_owner(init.m_owner)
        , m_name(init.m_name)
        , m_help(init.m_help)
        , m_internalData(this)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    Params(const InitParamsValue<T> & init)
        : m_allocator(BaseAllocator::create_Params(init.m_owner,this))
        , m_owner(init.m_owner)
        , m_name(init.m_name)
        , m_help(init.m_help)
        , m_internalData(this)
        , m_value(init.m_value)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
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

private:
    BaseAllocator::UPtr m_allocator;
    ParamsContainer * m_owner;
    const char * m_name;
    const char * m_help;
    InternalDataContainer m_internalData;
    T m_value;
    std::string m_default_value;

    const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
};


}


namespace assist {

template<class T>
using Params=core::Params<T>;

}
