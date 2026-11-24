#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/Allocator.h>

namespace assist::core {

class BaseConnectableParam;

class BaseParams : public virtual BaseData, public virtual Allocator {
    friend class BaseNode;
public:

    ~BaseParams() override {}

    virtual BaseConnectableParam * toConnectable() = 0;

private:
    // The BaseNode owns the returned shared_ptr. Params<T> remains an
    // embedded value object, not a heap-allocated graph node.
    virtual std::shared_ptr<BaseConnectableParam> create_connectable(BaseNode *) = 0;
};

class BaseConnectableParam : public core::BaseDataSignal, public InternalData {
public:

    ~BaseConnectableParam() override {}

    // Resolve the graph-facing proxy to its actual owning Params<T>. A
    // DataView must guard the owner's lifetime, not this lazy GUI proxy.
    virtual BaseData* owningData() { return this; }
};

template<class T>
class Params : public virtual BaseParams, public virtual DataValueString<T> {
    friend class ObjectFactoryBase;

public:

    Params(const InitParamsDefault<T> & init)
    : DataValueString<T>(to_string_safe<T>())
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    {
        m_owner->registerParam(this);
        init_safe(this,this->getValue());
    }

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    Params(InitParamsValue<T> && init)
    : DataValueString<T>(to_string_safe(init.m_value))
    , m_value(std::move(init.m_value))
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    {
        m_owner->registerParam(this);
        init_safe(this,this->getValue());
    }

    Allocator::Sentinelle destroySentinelle() const override { return Allocator::Sentinelle(this); }

    ~Params() override {
        destroySentinelle();
        m_owner->unregisterParam(this);
        m_connectable = nullptr;
    }

    const char * getName() const override { return m_name; }

    const char * getHelp() const override { return m_help; }

    inline size_t add_callback(std::function<void()> f) {
        size_t key = m_callbacks.size();
        while (m_callbacks.find(key) != m_callbacks.end()) key++;
        m_callbacks[key] = f;
        return key;
    }

    inline void del_callback(size_t key) {
        m_callbacks.erase(key);
    }

    const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    void copyVoidValueFromData(BaseData * data) override {
        if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
            const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(data->getValueVoid(),data->getDataTypeInfo());
            if (src==NULL) {
                std::cerr << "Cannot cast type " << getDataTypeInfo()
                          << " to " << data->getDataTypeInfo() << std::endl;
                return;
            }

            beginEdit() = *src;
            endEdit();
        } else {
            std::cerr << "Error copy operator is not defined for " << typeid(T) << std::endl;
        }
    }

    void copyVoidValueToData(BaseData * data) const override {
        if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
            T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(data->beginEditVoid(),data->getDataTypeInfo());
            if (dst==NULL) {
                std::cerr << "Cannot cast type " << getDataTypeInfo()
                          << " to " << data->getDataTypeInfo() << std::endl;
                return;
            }

            *dst = getValue();
            data->endEdit();
        } else {
            std::cerr << "Error copy operator is not defined for " << typeid(T) << std::endl;
        }
    }

    inline T & beginEdit() { return this->m_value; }

    inline const T & getValue() const { return this->m_value; }

    long getNbModification() const override {
        return this->m_modifications;
    }

    const void * getValueVoid() const override {
        return (const void*) &this->m_value;
    }

    void * beginEditVoid() override  {
        return (void*) &this->m_value;
    }

    void endEdit() override {
        this->m_modifications++;
        update_validity();
        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
            it->second();
        }
        if (auto c = toConnectable()) {
            core::TaskEvent_Modification ev(this);
            c->signal_modification.notify(&ev);
        }
    }

    void update_validity() override {
        bool last_valid = m_valid;
        m_valid = updateDataValid();

        if(!last_valid && m_valid) {
            core::TaskEvent_DataValidation ev(this);
            if (auto c = toConnectable()) c->signal_validation.notify(&ev);
        } else if (last_valid && !m_valid) {
            core::TaskEvent_DataInvalidation ev(this);
            if (auto c = toConnectable()) c->signal_invalidation.notify(&ev);
        }
    }

    BaseConnectableParam * toConnectable() override { return m_connectable; }

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }


private:
    const T * internal_value() const override { return &m_value; }

    T * internal_value() override { return &m_value; }

    T m_value;
    // Non-owning: BaseNode holds the shared lifetime of this adapter.
    BaseConnectableParam* m_connectable = nullptr;
    ParamsContainer * m_owner;
    const char * m_name;
    const char * m_help;
    std::unordered_map<size_t,std::function<void()> > m_callbacks;

    bool updateDataValid() {
        return is_validity_safe(this,getValue());
    }

    class ConnectableParam : public BaseConnectableParam {
    public:

        ConnectableParam(core::BaseNode * owner, Params<T> * p)
        // The embedded Params object cannot be owned by shared_ptr without
        // changing the public member-variable API. Keep a borrowed shared
        // handle; BaseNode destroys the adapter on unregisterParam(), before
        // the member Params<T> finishes destruction.
        : m_cast_offset(0)
        , m_param(p, [](Params<T>*) {})
        , m_owner(owner)
        , m_link(NULL) {}

        ~ConnectableParam() override {
            destroySentinelle();
            if (m_link) disconnect(m_link);
        }

        BaseData* owningData() override { return m_param.get(); }

        Allocator::Sentinelle destroySentinelle() const override {
            // Connections target this graph adapter, not the embedded Params.
            // Notify this adapter's listeners before its vtable disappears;
            // Params<T> emits its own, separate destruction notification.
            return Allocator::Sentinelle(this);
        }

        const char * getName() const override { return m_param->getName(); }

        const char * getHelp() const override { return m_param->getHelp(); }

        BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) m_owner; }

        void endEdit() override { m_param->endEdit(); }

        void copyVoidValueFromData(BaseData * data) override { m_param->copyVoidValueFromData(data); }

        void copyVoidValueToData(BaseData * data) const override { m_param->copyVoidValueToData(data); }

        T & beginEdit() { return m_param->beginEdit(); }

        const T & getValue() const { return m_param->getValue(); }

        template<class U = T,
                 std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
        inline void setValue(const T & v) { m_param->setValue(v); }

        std::string getValueString() const override { return m_param->getValueString(); }

        void setValueString(const std::string & v) override { m_param->setValueString(v); }

        std::string getDefaultValueString() const override { return m_param->getDefaultValueString(); }

        void * beginEditVoid() override { return m_param->beginEditVoid(); }

        long getNbModification() const override { return m_param->getNbModification(); }

        const void * getValueVoid() const override { return m_param->getValueVoid(); }

        bool updateDataValid() override { return m_param->updateDataValid(); }

        void update_validity() override { m_param->update_validity(); }

        bool canConnect(BaseDataSignal* c, std::stringstream* err = nullptr) const override {
            if (c == nullptr) {
                if (err) *err << "Connection failed: source signal pointer is null.";
                return false;
            }

            if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
                if (!can_validate_input_path(c,err))
                    return false;

                BaseDataSignal* incoming = c;
                while (incoming) {
                    if (incoming == this) {
                        if (err) *err << "Connection failed: cyclic signal connection detected.";
                        return false;
                    }
                    incoming = incoming->getLinked();
                }

                if (!core::helper::AbiCast::abi_dynamic_cast<T>(c->getValueVoid(),c->getDataTypeInfo())) {
                    if (err) *err << "Connection failed: incompatible data types ("
                             << c->getDataTypeInfo()
                             << " -> "
                             << getDataTypeInfo()
                             << ").";
                    return false;
                }

                return true;
            } else {
                if (err) *err << "Connection failed: this data is not copiable, it does not accept connections.";
                return false;
            }
        }

        void disconnect(BaseDataSignal * l) override {
            if (l==NULL) return;

            if (m_link == l) {
                if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
                    beginEdit() = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
                }

                m_link->signal_modification.remove_callback_on_event(
                    make_trampoline<&ConnectableParam::forward_signal_modification>(this));
                m_link->del_delete_callback(this);
                m_link = NULL;
                m_cast_offset = 0;
                endEdit();
            }
        }

        void connect(BaseDataSignal* l) override {
            if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
                if (! canConnect(l)) return;
                if (isConnected(l)) return;
                validate_input_path(l);

                disconnect(m_link);

                m_link = l;

                const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
                if (! value) {
                    std::cerr << "[DataNode] Error cannot cast " << l->getDataTypeInfo()
                              << " to " << getDataTypeInfo() << std::endl;
                    m_link = NULL;
                    return;
                }

                m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

                m_link->signal_modification.add_callback_on_event(this,make_trampoline<&ConnectableParam::forward_signal_modification>(this));

                m_link->add_delete_callback(this,[this]() {
                    // A source's most-derived destructor is running: never
                    // dereference it to copy one last value. The Params
                    // already holds the last forwarded value.
                    m_link = nullptr;
                    m_cast_offset = 0;
                    endEdit();
                });

                beginEdit() = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
                endEdit();
            }
        }

        void forward_signal_modification(core::TaskEvent_Modification * ) {
            if (!m_link) return;
            if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
                beginEdit() = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
                endEdit();
            }
        }

        BaseDataSignal * getLinked() const override { return m_link; }

        bool isLocalValid() const override { return true; }

        bool isConnected(const BaseDataSignal * source) const override { return m_link == source; }

        Iterable<BaseConnectable> connectedTo() const override {
            if (m_link) return makeSingleIterable<BaseConnectable>(m_link);
            else return makeEmptyIterable<BaseConnectable>();
        }

        const std::type_info& getDataTypeInfo() const override { return m_param->getDataTypeInfo(); }

    private:
        int m_cast_offset;
        std::shared_ptr<Params<T>> m_param; // borrowed handle; member owns storage
        core::BaseNode * m_owner;
        BaseDataSignal * m_link;
    };

    std::shared_ptr<BaseConnectableParam> create_connectable(core::BaseNode * n) override {
        // Exactly one persistent adapter per Params registered in a BaseNode.
        auto result = std::make_shared<ConnectableParam>(n, this);
        m_connectable = result.get();
        return result;
    }

};


}


namespace assist {

template<class T>
using Params=core::Params<T>;

}
