#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>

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
        SAVE_XML = 1<<2,
    } FlagParams;

    virtual const char * getName() const = 0;

    virtual const char * getHelp() const = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getDefaultValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual const void * getValueVoid() const = 0;

    virtual void * beginEditVoid() = 0;

    virtual long getNbModification() const = 0;

    virtual void endEdit() {
        this->m_modifications++;
        update_validity();

        //Finally we run callbacks
        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
            it->second();
        }
    }

    virtual void copyVoidValueFromData(BaseData * data) = 0;

    virtual void copyVoidValueToData(BaseData * data) const = 0;

    inline void addFlag(FlagParams f) { m_flag |= f; }

    inline void delFlag(FlagParams f) { m_flag &= ~f; }

    inline bool hasFlag(FlagParams f) const { return m_flag & f; }

    virtual void update_validity() = 0;

    inline bool isValid() const { return m_valid; }

    inline size_t add_callback(std::function<void()> f) {
        size_t key = m_callbacks.size();
        while (m_callbacks.find(key) != m_callbacks.end()) key++;
        m_callbacks[key] = f;
        return key;
    }

    inline void del_callback(size_t key) {
        m_callbacks.erase(key);
    }

private:
    int m_flag;

protected:
    bool m_valid;
    long m_modifications;
    std::map<size_t,std::function<void()> > m_callbacks;

    virtual bool updateDataValid() = 0;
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

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class SignalContainer : public virtual ConnectableInputTask {
public:

    void add_task_on_event(const std::type_info & info, LocalTask* t) override {
        // if (info == typeid(TaskEvent_Modification)) signal_modification.do_add_task_on_event(t);
        // else if (info == typeid(TaskEvent_DataValidation)) signal_validation.do_add_task_on_event(t);
        // else if (info == typeid(TaskEvent_DataInvalidation)) signal_invalidation.do_add_task_on_event(t);
        // else if (info == typeid(TaskEvent_Any)) {
        //     signal_modification.do_add_task_on_event(t);
        //     signal_validation.do_add_task_on_event(t);
        //     signal_invalidation.do_add_task_on_event(t);
        // }

        if (info == typeid(TaskEvent_Any)) {
            for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
                (*it)->do_add_task_on_event(t);
            }
        } else {
            for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
                if (info == (*it)->getTypeInfo()) {
                    (*it)->do_add_task_on_event(t);
                }
            }
        }
    }

    void del_task_on_event(const std::type_info & info, LocalTask* t) override {
        // if (info == typeid(TaskEvent_Modification)) signal_modification.do_del_task_on_event(t);
        // else if (info == typeid(TaskEvent_DataValidation)) signal_validation.do_del_task_on_event(t);
        // else if (info == typeid(TaskEvent_DataInvalidation)) signal_invalidation.do_del_task_on_event(t);
        // else if (info == typeid(TaskEvent_Any)) {
        //     signal_modification.do_del_task_on_event(t);
        //     signal_validation.do_del_task_on_event(t);
        //     signal_invalidation.do_del_task_on_event(t);
        // }


        if (info == typeid(TaskEvent_Any)) {
            for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
                (*it)->do_del_task_on_event(t);
            }
        } else {
            for (auto it=m_signals.cbegin();it!=m_signals.cend();it++) {
                if (info == (*it)->getTypeInfo()) {
                    (*it)->do_del_task_on_event(t);
                }
            }
        }
    }

    unsigned getNbEvent() const override {
        unsigned res = 0;
        for (auto it = m_signals.cbegin();it!=m_signals.cend();it++) {
            res+=(*it)->getNbEvent();
        }
        return res;
    }


    void addSignal(BaseSignal * s) {
        m_signals.insert(s);
    }

    const std::set<BaseSignal *> & getSignals() {
        return m_signals;
    }

protected:
    std::set<BaseSignal *> m_signals;
};


/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class BaseDataSignal : public BaseData, public virtual SignalContainer {
    friend class LocalTask;
public:

    Signal<TaskEvent_Modification> signal_modification;
    Signal<TaskEvent_DataValidation> signal_validation;
    Signal<TaskEvent_DataInvalidation> signal_invalidation;

    BaseDataSignal() {
        addSignal(&signal_modification);
        addSignal(&signal_validation);
        addSignal(&signal_invalidation);
    }

    virtual const char * getName() const override = 0;

    virtual const std::type_info & getDerivedTypeInfo() const { return typeid(*this); }

    void update_validity() override {
        bool last_valid = m_valid;
        m_valid = updateDataValid();

        if(!last_valid && m_valid) signal_validation.notify_event(this);
        else if (last_valid && !m_valid) signal_invalidation.notify_event(this);

        this->signal_modification.notify_event(this);
    }

};

class DataEvent_Validity {
public:
    DataEvent_Validity(const BaseData * owner) : m_owner(owner) {}

    inline const BaseData * getOwner() const { return m_owner; }

private:
    const BaseData * m_owner;
};

class DataEvent_Init {
public:
    DataEvent_Init(const BaseDataSignal * owner) : m_owner(owner) {}

    inline const BaseDataSignal * getOwner() const { return m_owner; }

private:
    const BaseDataSignal * m_owner;
};

//default function for validity test
template<class T>
inline bool operator<<(const DataEvent_Validity & dv,const T & /*val*/) {
    return dv.getOwner()->getNbModification() >= 1;
}

//default function for init function i.e. after creation connections
template<class T>
inline void operator<<(const DataEvent_Init & ,const T & /*val*/) {}



class BaseParams : public BaseData {
public:

    virtual Allocator * allocator() = 0;

};

}
