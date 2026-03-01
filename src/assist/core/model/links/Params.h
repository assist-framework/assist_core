#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/Allocator.h>

namespace assist::core {

class BaseParams : public BaseData, public virtual Allocator {
public:

    virtual ~BaseParams() {}

};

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
    }

    Params(InitParamsValue<T> && init)
    : m_value(std::move(init.m_value))
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_internalData(this)
    {
        m_owner->registerParam(this);
    }

    Allocator::Sentinelle destroySentinelle() const override { return Allocator::Sentinelle(this); }

    virtual ~Params() {
        destroySentinelle();
        m_owner->unregisterParam(this);
    }

    const char * getName() const override { return m_name; }

    const char * getHelp() const override { return m_help; }

    InternalDataContainer & internalData() override { return m_internalData; }

    inline size_t add_callback(std::function<void()> f) {
        size_t key = m_callbacks.size();
        while (m_callbacks.find(key) != m_callbacks.end()) key++;
        m_callbacks[key] = f;
        return key;
    }

    inline void del_callback(size_t key) {
        m_callbacks.erase(key);
    }

    void notify_signal_on_modification(core::TaskEvent_Modification * ) {
        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
            it->second();
        }
    }


    const std::type_info & getTypeInfo() const override { return typeid(T); }

    void copyVoidValueFromData(BaseData * data) override {
        const T * src = core::helper::AbiCast::abi_dynamic_cast<T>(data->getValueVoid(),data->getTypeInfo());

        if (src == NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseData * data) const override {
        T * dst = core::helper::AbiCast::abi_dynamic_cast<T>(data->beginEditVoid(),data->getTypeInfo());

        if (dst == NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        data->endEdit();
    }

    T & beginEdit() {
        return this->m_value;
    }

    const T & getValue() const {
        return this->m_value;
    }

    long getNbModification() const override {
        return this->m_modifications;
    }

    const void * getValueVoid() const override {
        return (const void*) &this->m_value;
    }

    void * beginEditVoid() override  {
        return (void*) &this->m_value;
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

    std::string getDefaultValueString() const override {
        return "";
    }

    void endEdit() override {
        this->m_modifications++;
        update_validity();
    }

    void update_validity() override {
        bool last_valid = m_valid;
        m_valid = updateDataValid();

        if(!last_valid && m_valid) {
            core::TaskEvent_DataValidation ev(this);
        } else if (last_valid && !m_valid) {
            core::TaskEvent_DataInvalidation ev(this);
        }
    }

private:
    T m_value;
    int m_cast_offset;
    std::string m_default_value;
    ParamsContainer * m_owner;
    const char * m_name;
    const char * m_help;
    InternalDataContainer m_internalData;
    std::map<size_t,std::function<void()> > m_callbacks;

    bool updateDataValid() {
        return DataEvent_Validity{this} << m_value;
    }
};


}


namespace assist {

template<class T>
using Params=core::Params<T>;

}
