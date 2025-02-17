#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>

namespace assist::core {

class BaseNode;
class BaseDataNode;



/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
class BaseDataContainer : public virtual BaseData, public ConnectableDeleteNotifier, public virtual SignalHandler, public virtual ConnectableInputTask {
    friend class LocalTask;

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


class DataEvent_Create {
public:
    DataEvent_Create(BaseNode * owner)
    : m_owner(owner){}

    inline BaseNode * getOwner() const { return m_owner; }

    template<class PARAM>
    inline void initParam(PARAM *& param,const char * name, const char * help) const {
        typename PARAM::TInitParamsValue init_params(name,help,dynamic_cast<ParametricContainer*>(m_owner));
        param = new PARAM(init_params);
    }

    template<class PARAM,class T>
    inline void initParam(PARAM *& param,const T & v,const char * name, const char * help) const {
        typename PARAM::TInitParams init_params(v,name,help,dynamic_cast<ParametricContainer*>(m_owner));
        param = new PARAM(init_params);
    }

private:
    mutable BaseNode * m_owner;
};

//template<class T>
//inline std::istream& operator >> ( std::istream& in, T& ) { return in; }

//template<class T>
//inline std::ostream& operator << ( std::ostream& out, const T& ) { return out; }

}
