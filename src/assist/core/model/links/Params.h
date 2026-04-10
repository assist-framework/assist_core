#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/Allocator.h>

namespace assist::core {

class BaseConnectableParam;

class BaseParams : public virtual BaseData, public virtual Allocator {
    friend class BaseNode;
public:

    virtual ~BaseParams() {}

    virtual BaseConnectableParam * getConnectable() = 0;

private:

    virtual void create_connectable(BaseNode *) = 0;
};

class BaseConnectableParam : public core::BaseDataSignal, public InternalData {
public:

    virtual ~BaseConnectableParam() {}
};

template<class T>
class Params : public virtual BaseParams, public virtual TBaseData<T> {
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
        DataEvent_DefaultValue{ss} << m_value;
        m_default_value = ss.str();
    }

    Params(InitParamsValue<T> && init)
    : m_value(std::move(init.m_value))
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_internalData(this)
    {
        m_owner->registerParam(this);

        std::ostringstream ss;
        DataEvent_DefaultValue{ss} << m_value;
        m_default_value = ss.str();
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

//    void notify_signal_on_modification(core::TaskEvent_Modification * ) {
//        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
//            it->second();
//        }
//    }


    const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    const std::type_info & getTypeInfo() const override { return typeid(Params<T>); }

    void copyVoidValueFromData(BaseData * data) override {
        const T * src = core::helper::AbiCast::abi_dynamic_cast<T>(data->getValueVoid(),data->getDataTypeInfo());

        if (src == NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getDataTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseData * data) const override {
        T * dst = core::helper::AbiCast::abi_dynamic_cast<T>(data->beginEditVoid(),data->getDataTypeInfo());

        if (dst == NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getDataTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        data->endEdit();
    }

    T & beginEdit() override {
        return this->m_value;
    }

    const T & getValue() const override {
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

    void setValue(const T & v) override {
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
        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
            it->second();
        }
        if (auto c = getConnectable()) {
            core::TaskEvent_Modification ev(this);
            c->signal_modification.notify(&ev);
        }
    }

    void update_validity() override {
        bool last_valid = m_valid;
        m_valid = updateDataValid();

        if(!last_valid && m_valid) {
            core::TaskEvent_DataValidation ev(this);
            if (auto c = getConnectable()) c->signal_validation.notify(&ev);
        } else if (last_valid && !m_valid) {
            core::TaskEvent_DataInvalidation ev(this);
            if (auto c = getConnectable()) c->signal_invalidation.notify(&ev);
        }
    }

    BaseConnectableParam * getConnectable() override {
        auto res = m_internalData.get<BaseConnectableParam>();
        if (res) return res.get();
        return NULL;
    }

private:
    T m_value;
    std::string m_default_value;
    ParamsContainer * m_owner;
    const char * m_name;
    const char * m_help;
    InternalDataContainer m_internalData;
    std::map<size_t,std::function<void()> > m_callbacks;

    bool updateDataValid() {
        return DataEvent_Validity{this} << m_value;
    }


    class ConnectableParam : public BaseConnectableParam {
    public:

        ConnectableParam(core::BaseNode * owner, Params<T> * p)
        : m_param(p)
        , m_owner(owner) {}

        Allocator::Sentinelle destroySentinelle() const override { return m_param->destroySentinelle(); }

        InternalDataContainer & internalData() override { return m_param->internalData(); }

        const char * getName() const override { return m_param->getName(); }

        const char * getHelp() const override { return m_param->getHelp(); }

        BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) m_owner; }

        void endEdit() override { m_param->endEdit(); }

        const std::type_info & getTypeInfo() const override { return m_param->getTypeInfo(); }

        void copyVoidValueFromData(BaseData * data) override { m_param->copyVoidValueFromData(data); }

        void copyVoidValueToData(BaseData * data) const override { m_param->copyVoidValueToData(data); }

        T & beginEdit() { return m_param->beginEdit(); }

        const T & getValue() const { return m_param->endEdit(); }

        inline void setValue(const T & v) { m_param->setValue(v); }

        std::string getValueString() const override { return m_param->getValueString(); }

        void setValueString(const char * v) override { m_param->setValueString(v); }

        std::string getDefaultValueString() const override { return m_param->getDefaultValueString(); }

        void * beginEditVoid() override { return m_param->beginEditVoid(); }

        long getNbModification() const override { return m_param->getNbModification(); }

        const void * getValueVoid() const override { return m_param->getValueVoid(); }

        bool updateDataValid() override { return m_param->updateDataValid(); }

        void update_validity() override { m_param->update_validity(); }

        bool canConnect(BaseDataSignal*, std::stringstream* err = nullptr) const override {
            if (err) *err << "Connection failed: this signal does not accept connections.";
            return false;
        }

        void disconnect(BaseDataSignal * ) override {}

        void connect(BaseDataSignal* ) override {}

        BaseDataSignal * getLinked() const override { return NULL; }

        bool isLocalValid() const override { return true; }

        bool isConnected(const BaseDataSignal * ) const override { return false; }

        Iterable<BaseConnectable> connectedTo() const override { return makeEmptyIterable<BaseConnectable>(); }

        const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    private:
        Params<T> * m_param;
        core::BaseNode * m_owner;
    };

    void create_connectable(core::BaseNode * n) override {
        m_internalData.get_or_create<BaseConnectableParam,ConnectableParam>(n,this);
    }

};


}


namespace assist {

template<class T>
using Params=core::Params<T>;

}
