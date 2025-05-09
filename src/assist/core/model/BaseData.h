#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>

namespace assist::core {

class BaseNode;
class BaseDataNode;

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class BaseDataContainer : public virtual BaseParams, public virtual BaseSignalHandler, public ConnectableDeleteNotifier, public virtual ConnectableInputTask {
    friend class LocalTask;
protected:
    std::set<std::shared_ptr<BaseSignalOut>> m_signals;

public:

    typedef std::shared_ptr<BaseDataContainer> SPtr;
    typedef std::weak_ptr<BaseDataContainer> WPtr;

    SignalOut<TaskEvent_Modification> signal_modification;
    SignalOut<TaskEvent_DataValidation> signal_validation;
    SignalOut<TaskEvent_DataInvalidation> signal_invalidation;

    BaseDataContainer()
    : signal_modification(initSignal(&signal_modification, "modification","Signal event called at data modification"))
    , signal_validation(initSignal(&signal_validation, "validation","Signal event called at data validation"))
    , signal_invalidation(initSignal(&signal_invalidation, "invalidation","Signal event called at data invalidation"))
    , m_valid(false)
    {}

    void unregisterOutputSignal(BaseSignalOut * s) override {
        for (auto it=m_signals.begin();it!=m_signals.end();it++) {
            if ((*it).get() == s) {
                m_signals.erase(it);
                return;
            }
        }
//        m_signals.erase(&s->getTypeInfo());
    }

    void registerOutputSignal(BaseSignalOut * s) override {
        for (auto it=m_signals.begin();it!=m_signals.end();it++) {
            if ((*it).get() == s) {
                return;
            }
        }

//        auto it = m_signals.find(&s->getTypeInfo());
//        if (it != m_signals.cend()) {
//            std::cerr << "Warning(error) : signal " << core::helper::NameDecoder::decodeFullName(s->getTypeInfo()) << " already registered " << std::endl;
//        }

        if (s->getOwner()!=NULL)
            s->getOwner()->unregisterOutputSignal(s);


        m_signals.insert(s->createShared());
        s->setOwner(this);
    }

    const std::set<std::shared_ptr<BaseSignalOut>> & getOutputSignals() const { return m_signals; }

    inline InitSignalOut initSignal(BaseSignalOut * , const char * name, const char * help) {
        return InitSignalOut(name,help, this);
    }

    virtual BaseSignalOut::WPtr getOutputSignal(const std::string & name) {
        for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return BaseSignalOut::WPtr();
    }


    virtual ~BaseDataContainer() {
        //It is important to notify listeners of delete AS SOON AS POSSIBLE since the data may be used in task callbacks
        notify_delete_to_listeners();
    }

    void add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) {
        if (info == typeid(TaskEvent_Any)) {
            for (auto it=getOutputSignals().cbegin();it!=getOutputSignals().cend();it++) {
                (*it)->add_task_on_event(info,i,t);
            }
        } else {
            for (auto it=getOutputSignals().cbegin();it!=getOutputSignals().cend();it++) {
                if ((*it)->getTypeInfo() == info) {
                    (*it)->add_task_on_event(info,i,t);
                }
            }
        }
    }

    void del_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) {
        if (info == typeid(TaskEvent_Any)) {
            for (auto it=getOutputSignals().cbegin();it!=getOutputSignals().cend();it++) {
                (*it)->del_task_on_event(info,i,t);
            }
        } else {
            for (auto it=getOutputSignals().cbegin();it!=getOutputSignals().cend();it++) {
                if ((*it)->getTypeInfo() == info) {
                    (*it)->del_task_on_event(info,i,t);
                }
            }
        }
    }

    virtual bool isValid() const { return m_valid; }

    virtual const std::type_info & getDerivedTypeInfo() const { return typeid(*this); }

    void invalidate() {
        bool last_valid = m_valid;
        m_valid = false;
        if (last_valid) signal_invalidation.notify_event(this);
    }

    void validate() {
        bool last_valid = m_valid;
        m_valid = true;
        if(!last_valid) signal_validation.notify_event(this);
    }

    unsigned getNbEvent(BaseConnectable * c) const override {
        unsigned res = 0;
        for (auto sig=getOutputSignals().cbegin();sig!=getOutputSignals().cend();sig++) {
            res += (*sig)->getNbEvent(c);
        }
        return res;
    }

protected:
    bool m_valid;

};

class DataEvent_Validity {
public:
    DataEvent_Validity(const BaseDataContainer * owner) : m_owner(owner) {}

    inline const BaseDataContainer * getOwner() const { return m_owner; }

private:
    const BaseDataContainer * m_owner;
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

    Params(const InitParams<T> & init)
        : m_owner(init.m_owner)
        , m_name(init.m_name)
        , m_help(init.m_help)
        , m_internalData(this)
        , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();

        m_owner->registerData(this);
    }

    Params(const InitParamsValue<T> & init)
        : m_owner(init.m_owner)
        , m_name(init.m_name)
        , m_help(init.m_help)
        , m_internalData(this)
        , m_value(init.m_value)
        , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();

        m_owner->registerData(this);
    }

    virtual ~Params() {
        if (m_owner)
            m_owner->unregisterData(this);
    }

    const std::string & getName() const override { return m_name; }

    const std::string & getHelp() const override { return m_help; }

    InternalDataContainer & internalData() override { return m_internalData; }

    virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    virtual void endEdit() override {
        this->m_modifications++;

        for (unsigned i=0;i<m_callbacks.size();i++) {
            m_callbacks[i]();
        }
    }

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

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

    std::string getDefaultValueString() const override { return m_default_value; }

private:
    ParamsContainer * m_owner;
    std::string m_name;
    const std::string m_help;
    std::vector<std::function<void()> > m_callbacks;
    InternalDataContainer m_internalData;
    T m_value;
    long m_modifications;
    std::string m_default_value;
};


}


namespace assist {

template<class T>
using Params=core::Params<T>;

}
