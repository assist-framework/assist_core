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

class BaseDataLinkContainer : public virtual BaseLink, public virtual BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataLinkContainer> SPtr;
    typedef std::weak_ptr<BaseDataLinkContainer> WPtr;

    BaseDataLinkContainer(const BaseLink::InitLink & init)
    : BaseLink(init)
    , BaseDataContainer() {}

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
        : InitLink(name,help,o) {}
    };

    DataOut(const BaseLink::InitLink & init)
    : BaseTDataContainer<T>()
    , BaseLink(init)
    , BaseDataLinkContainer(init)
    , m_internalData(this)
//    , m_callback(std::bind(&DataOut::default_callback,this,std::placeholders::_1))
    {
        init.m_owner->registerOutputData(this);
    }

    DataOut(const InitData & init)
    : BaseTDataContainer<T>(init.m_value)
    , BaseLink(init)
    , BaseDataLinkContainer(init)
    , m_internalData(this)
//    , m_callback(std::bind(&DataOut::default_callback,this,std::placeholders::_1))
    {
        init.m_owner->registerOutputData(this);
    }

    virtual ~DataOut() {
        m_owner->unregisterOutputData(this);
    }

    virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    InternalDataContainer & internalData() override { return m_internalData; }

    void endEdit() override {
		this->m_modifications++;
		if(checkValidityChange())
		{
			if(m_lastValidityStatus)
			{
//				TaskEvent_DataValidation::UPtr tempEvent = TaskEvent_DataValidation::create();
//				this->notify_event(tempEvent);
                notify_event(TaskEvent_DataValidation::create());
			}
			else
			{
//				TaskEvent_DataInvalidation::UPtr tempEvent = TaskEvent_DataInvalidation::create();
//				this->notify_event(tempEvent);
                notify_event(TaskEvent_DataInvalidation::create());
			}
		}

        notify_event(TaskEvent_Modification::create(this));
        //        m_owner->notify_link();
//        notify_event(TaskEvent_Modification::create(this));
//        BaseTDataContainer<T>::endEdit();
//        m_callback();
    }

//    void notify_event(TaskEvent::UPtr& e) override {
//        m_owner->notify_link(e,this);
//        this->notify_listeners(e);
//        m_callback(e);
//    }

//    void setCallback(std::function<void(core::TaskEvent::UPtr& )> f) {
//        m_callback = f;
//    }

private:
    InternalDataContainer m_internalData;
//    void default_callback(core::TaskEvent::UPtr& ) {}
//    std::function<void(core::TaskEvent::UPtr&)> m_callback;
};

}

namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

}
