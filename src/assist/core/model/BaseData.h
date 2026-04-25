#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/helper/BackTrace.h>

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

    virtual void setValueString(const char * str) = 0;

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


template<class T>
class TBaseData : public virtual BaseData {
public:

    virtual T & beginEdit() = 0;

    virtual const T & getValue() const = 0;

    virtual void setValue(const T & v) = 0;

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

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

struct DataEvent_Validity {
    const BaseData * owner;
};

struct DataEvent_Init {
    const BaseDataSignal * owner;
};

struct DataEvent_DefaultValue {
    std::ostringstream & out;
};

//default function for validity test
template<class T>
inline bool operator<<(const DataEvent_Validity & ev,const T & /*val*/) {
    return ev.owner->getNbModification() >= 1;
}

//default function for init function i.e. after creation connections
template<class T>
inline void operator<<(const DataEvent_Init & ,const T & /*val*/) {}


//default function for init function i.e. after creation connections
template<class T>
inline void operator<<(const DataEvent_DefaultValue & ev,const T & val) {
    ev.out << val;
}

template<class T>
class ConnectableData : public virtual BaseDataSignal, public virtual TBaseData<T> {
public:

    ConnectableData()
    : m_link(NULL)
    , m_cast_offset(0)
    , m_link_valid(false) {
        std::ostringstream ss;
        DataEvent_DefaultValue{ss} << m_value;
        m_default_value = ss.str();
    }

    ConnectableData(T&) = delete;  // pas de copy

    ConnectableData(T&& val)
    : m_link(NULL)
    , m_cast_offset(0)
    , m_link_valid(false)
    , m_value(std::move(val)) {
        std::ostringstream ss;
        DataEvent_DefaultValue{ss} << m_value;
        m_default_value = ss.str();
    }

    virtual ~ConnectableData() {
        disconnect(m_link);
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

    std::string getValueString() const override {
        if (m_link && m_link_valid) return m_link->getValueString();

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

    bool isLocalValid() const override {
        return m_link == NULL || m_link_valid==false;
    }

    bool updateDataValid() override {
        if (m_link) return m_link->isValid();
        return DataEvent_Validity{this} << m_value;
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

    std::string m_default_value;
protected:
    T m_value;
};


template<>
inline std::string TBaseData<std::string>::getValueString() const {
    return getValue();
}

template<>
inline void TBaseData<std::string>::setValueString(const char * v) {
    beginEdit() = std::string(v);
    endEdit();
}

}
