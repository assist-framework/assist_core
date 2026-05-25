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

template<bool>
class CopyData;

template<>
class CopyData<true> {
public:
    template<class T1>
    static inline void doCopy(T1 & dst, const T1 & src) { dst = src; }

};

template<>
class CopyData<false> {
public:
    template<class T1>
    static inline void doCopy(T1 & , const T1 & ) {
        std::cerr << "Error copy operator is not defined for " << helper::NameDecoder::decodeFullClassName(typeid(T1)) << std::endl;
    }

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


// ======================================================
// from_string_safe (C++17 version)
// ======================================================
template<class T>
inline void from_string_safe(T& v, const std::string& s) {
    std::istringstream ss(s);

    if constexpr (detail::has_fromStream<T>::value) {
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

template<class T>
class TBaseData : public virtual BaseData {
public:

    TBaseData(const T& val) {
        m_default_value = to_string_safe(val);
    }

    virtual T & beginEdit() = 0;

    virtual const T & getValue() const = 0;

    virtual void setValue(const T & v) = 0;

    std::string getValueString() const override {
        return to_string_safe(getValue());
    }

    void setValueString(const std::string & v) override {
        from_string_safe(beginEdit(),v);
        endEdit();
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

    virtual const char * getName() const override = 0;

    virtual const char * getHelp() const override = 0;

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

template<class T>
class ConnectableData : public virtual BaseDataSignal, public virtual TBaseData<T> {
public:

    ConnectableData()
    : TBaseData<T>(m_value)
    , m_link(NULL)
    , m_cast_offset(0)
    , m_link_valid(false) {}

    ConnectableData(T&) = delete;  // pas de copy

    ConnectableData(T&& val)
    : TBaseData<T>(val)
    , m_link(NULL)
    , m_cast_offset(0)
    , m_link_valid(false)
    , m_value(std::move(val)) {}

    virtual ~ConnectableData() {
        disconnect(m_link);
    }

    Iterable<BaseInternalSignal> getSignals() const override {
        auto res = makeMultiIterable<BaseInternalSignal>();
        res.add(SignalContainer::getSignals());
        if constexpr (std::is_base_of_v<SignalContainer, T>) {
            if (auto c = static_cast<const SignalContainer*>(&m_value)) {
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
                          << core::helper::NameDecoder::decodeFullName(c->getDataTypeInfo())
                          << " -> "
                          << core::helper::NameDecoder::decodeFullName(getDataTypeInfo())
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
            std::cerr << "[DataNode] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getDataTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
            m_link = NULL;
            return;
        }

        m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

        m_link_valid = true;
        this->m_modifications = m_link->getNbModification();

        m_link->signal_modification.add_requirement_on_event(this,make_trampoline<&ConnectableData::forward_signal_modification>(this));
        m_link->signal_validation.add_requirement_on_event(this,make_trampoline<&ConnectableData::forward_signal_validation>(this));
        m_link->signal_invalidation.add_requirement_on_event(this,make_trampoline<&ConnectableData::forward_signal_invalidation>(this));

        m_link->add_delete_callback(this,[this]() { disconnect(m_link);});

        endEdit();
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
            CopyData<std::is_copy_constructible<T>::value>::doCopy(this->m_value,
                                                                   *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)));

            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid = false;

            m_cast_offset = 0;

            m_link->signal_modification.del_requirement_function<&ConnectableData::forward_signal_modification>();
            m_link->signal_validation.del_requirement_function<&ConnectableData::forward_signal_validation>();
            m_link->signal_invalidation.del_requirement_function<&ConnectableData::forward_signal_invalidation>();

            m_link->del_delete_callback(this);

            m_link = NULL;

            endEdit();
        }
    }

    const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    void copyVoidValueFromData(BaseData * data) override {
        const T * src = core::helper::AbiCast::abi_dynamic_cast<T>(data->getValueVoid(),data->getDataTypeInfo());

        if (src == NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getDataTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getDataTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseData * data) const override {
        T * dst = core::helper::AbiCast::abi_dynamic_cast<T>(data->beginEditVoid(),data->getDataTypeInfo());

        if (dst == NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getDataTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getDataTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        data->endEdit();
    }

    T & beginEdit() override {
        if (m_link && m_link_valid) {
                       // std::cout << "BE BEFORE VAL " << this->m_value << std::endl;
            //            std::cout << "BE BEFORE LINK " << *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)) << std::endl;

            CopyData<std::is_copy_constructible<T>::value>::doCopy(this->m_value,
                                                                   *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)));

            //            std::cout << "BE AFTER " << this->m_value << std::endl;

            // this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }
        // std::cout << "RETURN LOCAL" << std::endl;
        return this->m_value;
    }

    const T & getValue() const override {
        if (m_link && m_link_valid) {
            return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
        }
        return this->m_value;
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

        return (const void*) &this->m_value;
    }

    void * beginEditVoid() override  {
        //do not break link
        if (m_link && m_link_valid) {
            //            std::cout << "COPY BEFORE VAL " << this->m_value << std::endl;
            //            std::cout << "COPY BEFORE LINK " << *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)) << std::endl;

            CopyData<std::is_copy_constructible<T>::value>::doCopy(this->m_value,
                                                                   *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)));

            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }

        return (void*) &this->m_value;
    }

    void setValue(const T & v) override {
        beginEdit() = v;
        endEdit();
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

private:
    BaseDataSignal * m_link;
    int m_cast_offset;
    bool m_link_valid;

protected:
    T m_value;
};


template<>
inline std::string TBaseData<std::string>::getValueString() const {
    return getValue();
}

template<>
inline void TBaseData<std::string>::setValueString(const std::string & v) {
    beginEdit() = std::string(v);
    endEdit();
}

//Specific type to force cast connections
//Warning dangerous cast. Needed for sofa
class DataForceCast : public core::BaseDataSignal {
public:

    DataForceCast()
    : m_force_cast(NULL)
    {}

    void setForceCast(const std::type_info * t) { m_force_cast = t; }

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
