#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>

namespace assist::core {

class BaseNode;
class BaseDataNode;

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class BaseDataContainer : public BaseParams, public virtual ConnectableInputTask {
    friend class LocalTask;
public:

    typedef std::shared_ptr<BaseDataContainer> SPtr;
    typedef std::weak_ptr<BaseDataContainer> WPtr;

    BaseDataContainer()
    {}

    void add_task_on_event(const std::type_info & info, LocalTask* t) override {
        if (info == typeid(TaskEvent_Modification)) signal_modification.add_task_on_event(t);
        else if (info == typeid(TaskEvent_DataValidation)) signal_validation.add_task_on_event(t);
        else if (info == typeid(TaskEvent_DataInvalidation)) signal_invalidation.add_task_on_event(t);
        else if (info == typeid(TaskEvent_Any)) {
            signal_modification.add_task_on_event(t);
            signal_validation.add_task_on_event(t);
            signal_invalidation.add_task_on_event(t);
        }
    }

    void del_task_on_event(const std::type_info & info, LocalTask* t) override {
        if (info == typeid(TaskEvent_Modification)) signal_modification.del_task_on_event(t);
        else if (info == typeid(TaskEvent_DataValidation)) signal_validation.del_task_on_event(t);
        else if (info == typeid(TaskEvent_DataInvalidation)) signal_invalidation.del_task_on_event(t);
        else if (info == typeid(TaskEvent_Any)) {
            signal_modification.del_task_on_event(t);
            signal_validation.del_task_on_event(t);
            signal_invalidation.del_task_on_event(t);
        }
    }


    virtual const std::type_info & getDerivedTypeInfo() const { return typeid(*this); }

    unsigned getNbEvent() const override {
        unsigned res = 0;
        res += signal_modification.getNbEvent();
        res += signal_validation.getNbEvent();
        res += signal_invalidation.getNbEvent();
        return res;
    }

};

class DataEvent_Validity {
public:
    DataEvent_Validity(const BaseParams * owner) : m_owner(owner) {}

    inline const BaseParams * getOwner() const { return m_owner; }

private:
    const BaseParams * m_owner;
};

class DataEvent_Init {
public:
    DataEvent_Init(const BaseDataContainer * owner) : m_owner(owner) {}

    inline const BaseDataContainer * getOwner() const { return m_owner; }

private:
    const BaseDataContainer * m_owner;
};

//default function for validity test
template<class T>
inline bool operator<<(const DataEvent_Validity & dv,const T & /*val*/) {
    return dv.getOwner()->getNbModification() >= 1;
}

//default function for init function i.e. after creation connections
template<class T>
inline void operator<<(const DataEvent_Init & ,const T & /*val*/) {}



template<class T>
class Params : public BaseParams {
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

    bool updateDataValid() override {
        return DataEvent_Validity(this) << m_value;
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
