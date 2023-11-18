#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

class BaseDataLinkContainer : public virtual BaseLink, public virtual BaseDataContainer, public DataContainerAccessor {
public:
    typedef std::shared_ptr<BaseDataLinkContainer> SPtr;
    typedef std::weak_ptr<BaseDataLinkContainer> WPtr;

//    BaseDataLinkContainer(const BaseLink::InitLink & init)
//    : BaseLink(init)
//    , BaseDataContainer() {}

    const std::string & getName() const { return BaseLink::getName(); }
};

template<class T>
class DataOut : public virtual BaseTDataContainer<T>, public virtual BaseDataLinkContainer {
public:
    typedef std::shared_ptr<DataOut<T> > SPtr;
    typedef std::weak_ptr<DataOut<T> > WPtr;

    class InitData : public BaseLink::InitLink {
    public:
        T m_value;

        InitData(const T & v, const std::string & name, const std::string & help, BaseLinkContainer * o)
        : InitLink(name,help,o)
        , m_value(v){}

        InitData(const std::string & name, const std::string & help, BaseLinkContainer * o)
        : InitLink(name,help,o)
        , m_value(T()) {}
    };

    DataOut(const BaseLink::InitLink & init)
    : BaseTDataContainer<T>()
    , BaseLink(init)
    , BaseDataLinkContainer()
    , m_internalData(this)
    {
        init.m_owner->registerOutputData(this);
    }

    DataOut(const InitData & init)
    : BaseTDataContainer<T>(init.m_value)
    , BaseLink(init)
    , BaseDataLinkContainer()
    , m_internalData(this)
    {
        init.m_owner->registerOutputData(this);
    }

    virtual ~DataOut() {
        //It is important to notify listeners of delete AS SOON AS POSSIBLE since the data may be used in task callbacks
        //Note that normall calling at BaseTDataContainer<T> is sufficient but for safety we call is here
        notify_delete_to_listeners();

        if (m_owner)
            m_owner->unregisterOutputData(this);
    }

    virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    InternalDataContainer & internalData() override { return m_internalData; }

//    inline BaseDataContainer * getData() override { return this; }

    bool hasData(const BaseDataContainer * d) override { return d==this; }

    void add_task_on_event(const std::type_info * info, TaskNode * i,LocalTask* t) override {
        BaseTDataContainer<T>::add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info * info, TaskNode * i,LocalTask* t) override {
        BaseTDataContainer<T>::del_task_on_event(info,i,t);
    }

    void endEdit() override {
        this->m_modifications++;

        bool last_valid = this->m_valid;
        this->m_valid = DataEvent_Validity(this) << this->m_value;

        if(this->m_valid && !last_valid) {
            notify_event(TaskEvent_DataValidation::create(this));
        } else if (! this->m_valid && last_valid) {
            notify_event(TaskEvent_DataInvalidation::create(this));
        }

        notify_event(TaskEvent_Modification::create(this));
    }

private:
    InternalDataContainer m_internalData;
};

}

namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

}
