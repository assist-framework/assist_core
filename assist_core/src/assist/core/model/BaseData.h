#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/helper/BackTrace.h>
#include <type_traits>
#include <sstream>
#include <string>
#include <iostream>

namespace assist::core {

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class BaseData : public virtual Base, public virtual InternalDataOwner {
    friend class DataContainer;
public:

    BaseData()
        : m_flag(0)
        , m_valid(false)
        , m_modifications(0){}

    BaseData(BaseData&&) = delete;
    BaseData& operator=(BaseData&&) = delete;

    typedef enum {
        NO_SAVE = 1<<1,
    } FlagParams;

    virtual const char * getName() const = 0;

    virtual const char * getHelp() const = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getDefaultValueString() const = 0;

    virtual void setValueString(const std::string & str) = 0;

    virtual const void * getValueVoid() const = 0;

    virtual void * beginEditVoid() = 0;

    virtual long getNbModification() const = 0;

    virtual void endEdit() = 0;

    virtual void copyVoidValueFromData(BaseData * data) = 0;

    virtual void copyVoidValueToData(BaseData * data) const = 0;

    inline void addFlag(FlagParams f) { m_flag |= f; }

    inline void delFlag(FlagParams f) { m_flag &= ~f; }

    inline bool hasFlag(FlagParams f) const { return m_flag & f; }

    virtual void update_validity() = 0;

    virtual bool isValid() const { return m_valid; }

    virtual const std::type_info& getDataTypeInfo() const = 0;

private:
    int m_flag;

protected:
    bool m_valid;
    long m_modifications;
};

namespace detail {

// ============================
// has_toStream
// ============================
template<class, class = void>
struct has_toStream : std::false_type {};

template<class T>
struct has_toStream<T,
    std::void_t<
        decltype(std::declval<const T&>().toStream(std::declval<std::ostream&>()))
    >
> : std::true_type {};

template<class T, class = void>
struct has_ostream : std::false_type {};

template<class T>
struct has_ostream<T,
    std::void_t<decltype(std::declval<std::ostream&>() << std::declval<const T&>())>
> : std::true_type {};

// ============================
// has_fromStream
// ============================
template<class, class = void>
struct has_fromStream : std::false_type {};

template<class T>
struct has_fromStream<T,
    std::void_t<
        decltype(std::declval<T&>().fromStream(std::declval<std::istream&>()))
    >
> : std::true_type {};

template<class T, class = void>
struct has_istream : std::false_type {};

template<class T>
struct has_istream<T,
    std::void_t<decltype(std::declval<std::istream&>() >> std::declval<T&>())>
> : std::true_type {};

// ============================
// has_init
// ============================
template<class, class, class = void>
struct has_init : std::false_type {};

template<class T,class OWNER>
struct has_init<T,OWNER,
    std::void_t<
        decltype(std::declval<T&>().init(std::declval<const OWNER *>()))
    >
> : std::true_type {};


// ============================
// has_updateValidity
// ============================
template<class, class = void>
struct has_isValid : std::false_type {};

template<class T>
struct has_isValid<T,
    std::void_t<
        decltype(std::declval<T&>().isValid())
    >
> : std::true_type {};

} // namespace detail


// ======================================================
// to_string_safe (C++17 version)
// ======================================================
template<class T>
inline std::string to_string_safe(const T& v) {
    std::ostringstream ss;

    if constexpr (detail::has_toStream<T>::value) {
        v.toStream(ss);
        return ss.str();
    }
    else if constexpr (detail::has_ostream<T>::value) {
        ss << v;
        return ss.str();
    }

    return "";
}

template<class T>
inline std::string to_string_safe() {
    std::ostringstream ss;

    if constexpr (detail::has_toStream<T>::value && std::is_default_constructible_v<T>) {
        T{}.toStream(ss);
        return ss.str();
    }
    else if constexpr (detail::has_ostream<T>::value && std::is_default_constructible_v<T>) {
        ss << T{};
        return ss.str();
    }

    return "";
}


// ======================================================
// from_string_safe (C++17 version)
// ======================================================
template<class T>
inline void from_string_safe(T& v, const std::string& s) {
    std::istringstream ss(s);

    if constexpr (std::is_same_v<T, bool>) {
        // Scene attributes use both textual booleans and numeric 0/1.
        // A plain stream extraction cannot read "true" without boolalpha.
        // Parse into a temporary to preserve the existing value on failure.
        bool parsed = false;
        ss >> std::boolalpha >> parsed;
        if (ss) {
            ss >> std::ws;
            if (ss.eof()) {
                v = parsed;
                return;
            }
        }
        ss.clear();
        ss.str(s);
        ss >> std::noboolalpha >> parsed;
        if (ss) {
            ss >> std::ws;
            if (ss.eof()) v = parsed;
        }
    } else if constexpr (detail::has_fromStream<T>::value) {
        v.fromStream(ss);
    } else if constexpr (detail::has_istream<T>::value) {
        ss >> v;
    }

}


// ======================================================
// init_safe
// ======================================================
template<class T,class OWNER>
inline void init_safe(const OWNER * owner,T& v) {
    if constexpr (detail::has_init<T,OWNER>::value) {
        v.init(owner);
    }
}


// ======================================================
// is_validity_safe
// ======================================================
template<class T,class OWNER>
inline bool is_validity_safe(const OWNER * owner,const T& v) {
    if constexpr (detail::has_isValid<T>::value) {
        return v.isValid();
    } else {
        return owner->getNbModification() != 0; // default behavior
    }
}

//small class to get the value string at constructor
template<class T>
class DataValueAccessor : public virtual BaseData {
protected:

    virtual const T * internal_value() const = 0;

    virtual T * internal_value() = 0;

};


//small class to get the value string at constructor
template<class T>
class DataValueString : public virtual DataValueAccessor<T> {
public:

    DataValueString(const std::string & default_str) {
        m_default_value = default_str;
    }

    std::string getValueString() const override {
        return to_string_safe(*this->internal_value());
    }

    void setValueString(const std::string & v) override {
        from_string_safe(*this->internal_value(),v);
        this->endEdit();
    }

    std::string getDefaultValueString() const override {
        return m_default_value;
    }

private:
    std::string m_default_value;
};

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class BaseDataSignal : public virtual BaseData, public virtual BaseConnectable {
public:

    InternalSignal<TaskEvent_Modification> signal_modification;
    InternalSignal<TaskEvent_DataValidation> signal_validation;
    InternalSignal<TaskEvent_DataInvalidation> signal_invalidation;

    BaseDataSignal() :
        signal_modification(this),
        signal_validation(this),
        signal_invalidation(this)
    {}

    const char * getName() const override = 0;

    const char * getHelp() const override = 0;

    void update_validity() override {
        bool last_valid = m_valid;
        m_valid = updateDataValid();

        if(!last_valid && m_valid) {
            core::TaskEvent_DataValidation ev(this);
            signal_validation.notify(&ev);
        } else if (last_valid && !m_valid) {
            core::TaskEvent_DataInvalidation ev(this);
            signal_invalidation.notify(&ev);
        }
    }

    virtual bool canConnect(BaseDataSignal* c, std::stringstream* err = nullptr) const = 0;

    bool canConnect(TaskInput_BaseConnectable* c, std::stringstream* err = nullptr) const;

    virtual void connect(BaseDataSignal * l) = 0;

    virtual void disconnect(BaseDataSignal * l) = 0;

    void connect(TaskInput_BaseConnectable * c);

    void disconnect(TaskInput_BaseConnectable * c);

    virtual BaseDataSignal * getLinked() const = 0;

    virtual bool isLocalValid() const = 0;

    virtual bool isConnected(const BaseDataSignal * l) const = 0;

    bool isInputConnectable() const override { return true; }

    bool isOutputConnectable() const override { return true; }

private:
    virtual bool updateDataValid() = 0;
};

class BaseDataInterface : public core::BaseDataSignal {
public:
};

/** A local owner of Data, with *no* incoming data link.
 *
 * DataNode<T> uses this lightweight, value-owning model. Components which
 * need a local value and an optional external source keep using the existing
 * ConnectableData<T> implementation through DataLinkInOut<T>.
 */
template<class T>
class OwnedData : public virtual BaseDataSignal, public virtual DataValueString<T> {
public:
    OwnedData()
        : DataValueString<T>(to_string_safe<T>()), m_value(T{}) {}

    template<class U = T, std::enable_if_t<std::is_copy_constructible<U>::value, int> = 0>
    explicit OwnedData(const T& value)
        : DataValueString<T>(to_string_safe(value)), m_value(value) {}

    const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    // Preserve DataNode's introspection for values which themselves own
    // signals (for example a value implementing SignalContainer).
    Iterable<BaseInternalSignal> getSignals() const override {
        auto result = makeMultiIterable<BaseInternalSignal>();
        result.add(SignalContainer::getSignals());
        if constexpr (std::is_base_of_v<SignalContainer, T>) {
            if (auto* signals = static_cast<const SignalContainer*>(&m_value))
                result.add(signals->getSignals());
        }
        return result;
    }

    const T& getValue() const { return m_value; }
    T& beginEdit() { return m_value; }

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    void setValue(const T& value) {
        beginEdit() = value;
        endEdit();
    }

    const void* getValueVoid() const override { return &m_value; }
    void* beginEditVoid() override { return &m_value; }
    long getNbModification() const override { return this->m_modifications; }

    void endEdit() override {
        ++this->m_modifications;
        update_validity();
        signal_modification.notify_event(this);
    }

    void copyVoidValueFromData(BaseData* data) override {
        if constexpr (std::is_copy_assignable_v<T>) {
            if (!data) return;
            const T* value = core::helper::AbiCast::abi_dynamic_cast<T>(
                data->getValueVoid(), data->getDataTypeInfo());
            if (!value) {
                std::cerr << "[OwnedData] Cannot copy incompatible data into '"
                          << this->getName() << "'." << std::endl;
                return;
            }
            setValue(*value);
        } else {
            std::cerr << "[OwnedData] Type is not copy assignable." << std::endl;
        }
    }

    void copyVoidValueToData(BaseData* data) const override {
        if constexpr (std::is_copy_assignable_v<T>) {
            if (!data) return;
            T* value = core::helper::AbiCast::abi_dynamic_cast<T>(
                data->beginEditVoid(), data->getDataTypeInfo());
            if (!value) {
                std::cerr << "[OwnedData] Cannot copy incompatible destination." << std::endl;
                return;
            }
            *value = m_value;
            data->endEdit();
        } else {
            std::cerr << "[OwnedData] Type is not copy assignable." << std::endl;
        }
    }

    bool isLocalValid() const override { return true; }
    BaseDataSignal* getLinked() const override { return nullptr; }
    bool isConnected(const BaseDataSignal*) const override { return false; }
    bool isInputConnectable() const override { return false; }
    bool isOutputConnectable() const override { return true; }

    bool canConnect(BaseDataSignal*, std::stringstream* error = nullptr) const override {
        if (error) *error << "OwnedData has no incoming data link; use DataLinkInOut or DataView.";
        return false;
    }
    void connect(BaseDataSignal*) override {}
    void disconnect(BaseDataSignal*) override {}
    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

protected:
    const T* internal_value() const override { return &m_value; }
    T* internal_value() override { return &m_value; }
    bool updateDataValid() override { return is_validity_safe(this, getValue()); }

private:
    T m_value;
};

//This class has been added so that it does not hold the data but manage all the connections with the data
//This is needed if you want to have a data holding an abstract type where value cannot be instantiated
//It is still possible to inherit from this class to get the logic around connections
template<class T>
class BaseConnectableData : public virtual BaseDataSignal, public virtual DataValueString<T> {
public:

    BaseConnectableData(T&) = delete;  // pas de copy

    ~BaseConnectableData() override { disconnectForDestruction(m_link); }

    Iterable<BaseInternalSignal> getSignals() const override {
        auto res = makeMultiIterable<BaseInternalSignal>();
        res.add(SignalContainer::getSignals());
        if constexpr (std::is_base_of_v<SignalContainer, T>) {
            if (auto c = static_cast<const SignalContainer*>(this->internal_value())) {
                res.add(c->getSignals());
            }
        }
        return res;
    }

    void endEdit() override {
        this->m_modifications++;
        update_validity();
        signal_modification.notify_event(this);
    }

    bool canConnect(BaseDataSignal* c, std::stringstream* err = nullptr) const override {
        if (c == nullptr) {
            if (err) *err << "Connection failed: source signal pointer is null.";
            return false;
        }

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
    }

    void connect(BaseDataSignal * l) override {
        if (! canConnect(l)) return;
        if (isConnected(l)) return;
        validate_input_path(l);

        disconnect(m_link);

        m_link = l;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
        if (! value) {
            std::cerr << "[DataNode] Error cannot cast " << l->getDataTypeInfo()
                      << " to " << typeid(T) << std::endl;
            m_link = NULL;
            return;
        }

        m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

        m_link_valid = true;
        this->m_modifications = m_link->getNbModification();

        m_link->signal_modification.add_callback_on_event(this,make_trampoline<&BaseConnectableData::forward_signal_modification>(this));
        m_link->signal_validation.add_callback_on_event(this,make_trampoline<&BaseConnectableData::forward_signal_validation>(this));
        m_link->signal_invalidation.add_callback_on_event(this,make_trampoline<&BaseConnectableData::forward_signal_invalidation>(this));

        m_link->add_delete_callback(this,[this]() { disconnect(m_link);});

        endEdit();
        // Creation is complete: reconcile any SOFA boundary crossed by this
        // link immediately, including links made outside the node editor.
        notifyConnectionStateChanged(l);
    }

    void forward_signal_modification(core::TaskEvent_Modification * s) {
        m_link_valid = true;
        signal_modification.notify(s);
    }

    void forward_signal_validation(core::TaskEvent_DataValidation * s) {
        signal_validation.notify(s);
    }

    void forward_signal_invalidation(core::TaskEvent_DataInvalidation * s) {
        signal_invalidation.notify(s);
    }

    bool isValid() const override { return m_link_valid ? m_link->isValid() : m_valid; }

    BaseDataSignal * getLinked() const override { return m_link; }

    void disconnect(BaseDataSignal * l) override {
        if (l==NULL) return;

        if (m_link == l) {
            if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
                *this->internal_value() = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            }

            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid = false;

            m_cast_offset = 0;

            m_link->signal_modification.del_callback_function<&BaseConnectableData::forward_signal_modification>();
            m_link->signal_validation.del_callback_function<&BaseConnectableData::forward_signal_validation>();
            m_link->signal_invalidation.del_callback_function<&BaseConnectableData::forward_signal_invalidation>();

            m_link->del_delete_callback(this);

            m_link = NULL;

            endEdit();
            notifyConnectionStateChanged(l);
        }
    }

protected:
    // Destructors run after the most-derived BaseConnectableOwner has already
    // started disappearing.  Keep the source-side callback lists consistent,
    // but do not copy the value, emit signals, or notify the owner: all three
    // paths require virtual state which is no longer safe to query here.
    void disconnectForDestruction(BaseDataSignal * l) {
        if (l == NULL || m_link != l) return;

        m_link->signal_modification.del_callback_function<&BaseConnectableData::forward_signal_modification>();
        m_link->signal_validation.del_callback_function<&BaseConnectableData::forward_signal_validation>();
        m_link->signal_invalidation.del_callback_function<&BaseConnectableData::forward_signal_invalidation>();
        m_link->del_delete_callback(this);

        m_link = NULL;
        m_cast_offset = 0;
        m_link_valid = false;
    }

public:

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

    inline T & beginEdit() {
        if (m_link && m_link_valid) {
            if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
                *this->internal_value() = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            }

            // this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }
        // std::cout << "RETURN LOCAL" << std::endl;
        return *this->internal_value();
    }

    inline const T & getValue() const {
        if (m_link && m_link_valid) {
            return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
        }
        return *this->internal_value();
    }

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    long getNbModification() const override {
        if (m_link && m_link_valid) return m_link->getNbModification();
        return this->m_modifications;
    }

    const void * getValueVoid() const override {
        if (m_link && m_link_valid) {
            // return reinterpret_cast<const T*>(m_link->getValueVoid());
            return (const void *) ((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
        }

        return (const void*) this->internal_value();
    }

    void * beginEditVoid() override  {
        //do not break link
        if (m_link && m_link_valid) {
            if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
                *this->internal_value() = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            }

            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }

        return (void*) this->internal_value();
    }

    bool isLocalValid() const override {
        return m_link == NULL || m_link_valid==false;
    }

    bool updateDataValid() override {
        if (m_link) return m_link->isValid();
        return is_validity_safe(this,getValue());
    }

    bool isConnected(const BaseDataSignal * l) const override {
        return m_link == l ;
    }

    Iterable<BaseConnectable> connectedTo() const override {
        if (m_link) return makeSingleIterable<BaseConnectable>(m_link);
        else return makeEmptyIterable<BaseConnectable>();
    }

protected:
    BaseDataSignal * m_link;
    int m_cast_offset;
    bool m_link_valid;

    BaseConnectableData(const std::string & default_value)
    : DataValueString<T>(default_value)
    , m_link(NULL)
    , m_cast_offset(0)
    , m_link_valid(false) {}

};

//This class is a simple wrapper to BaseConnectableData hlong the data (no abstract)
//functions getvalue/beginedit are overloaded (but not virtual) so that final class uses inlines access to m_value
template<class T>
class ConnectableData : public BaseConnectableData<T> {
public:

    ConnectableData()
    : BaseConnectableData<T>(to_string_safe<T>())
    , m_value(T{})
    {}

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    ConnectableData(T&& val)
    : BaseConnectableData<T>(to_string_safe(val))
    , m_value(std::move(val))
    {}

    ~ConnectableData() override {
        this->disconnectForDestruction(this->m_link);
    }


    inline T & beginEdit() {
        if (this->m_link && this->m_link_valid) {
            if constexpr (std::is_copy_assignable_v<T> && std::is_move_assignable_v<T> && std::is_copy_constructible<T>::value) {
                *this->internal_value() = *((const T*) ((char *) this->m_link->getValueVoid() + this->m_cast_offset));
            }

            // this->m_modifications = m_link->getNbModification();
            this->m_valid = this->m_link->isValid();
            this->m_link_valid=false;
        }
        // std::cout << "RETURN LOCAL" << std::endl;
        return m_value;
    }

    inline const T & getValue() const {
        if (this->m_link && this->m_link_valid) {
            return *((const T*) ((char *) this->m_link->getValueVoid() + this->m_cast_offset));
        }
        return m_value;
    }

protected:
    T * internal_value() override { return &m_value; }
    const T * internal_value() const override { return &m_value; }

private:
    T m_value;
};


template<>
inline std::string DataValueString<std::string>::getValueString() const {
    return *this->internal_value();
}

template<>
inline void DataValueString<std::string>::setValueString(const std::string & v) {
    *this->internal_value() = std::string(v);
    endEdit();
}

//Specific type to force cast connections
//Warning dangerous cast. Needed for sofa
class DataForceCast : public core::BaseDataSignal {
public:

    DataForceCast()
    : m_force_cast(NULL)
    {}

    virtual bool canForceCast(const std::type_info & t) = 0;

    void setForceCast(const std::type_info & t) {
        if (canForceCast(t)) m_force_cast = &t;
    }

    void clearForceCast() { m_force_cast = NULL; }

    const std::type_info& getDataTypeInfo() const override {
        if (m_force_cast) return *m_force_cast;
        return getRealDataTypeInfo();
    }

protected:
    const std::type_info * m_force_cast;

    virtual const std::type_info& getRealDataTypeInfo() const = 0;
};

}
