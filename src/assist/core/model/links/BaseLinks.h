#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/DataNode.h>

namespace assist::core {

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseLink : public virtual Base, public virtual InternalDataOwner {
public:

    class InitLink {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseLinkContainer * m_owner;

        InitLink(const std::string & name, const std::string & help, BaseLinkContainer * o)
        : m_name(name),  m_help(help), m_owner(o) {}
	};

	BaseLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

	const std::string & getName() const { return m_name; }

    void setName(const char * n) { m_name = std::string(n); }

    BaseLinkContainer * getOwner() { return m_owner; }

protected:
    std::string m_name;
    std::string m_help;
    BaseLinkContainer * m_owner;

    virtual void notify_event(TaskEvent::UPtr& e)  = 0;
};

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink : public BaseLink {
public:

    BaseDataLink(const BaseLink::InitLink & init)
    : BaseLink(init) {}

    virtual ~BaseDataLink() = default;

    virtual bool isConnected() const = 0;

    //test is the link is actually linked to a real data. This is usefull for inout that may be connected to another inout but not yet to a data
    virtual bool isConnectedToData() const = 0;

    virtual bool canConnect(BaseDataContainer * l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual BaseDataContainer * getLinked() const = 0;

    virtual void disconnect() = 0;

	virtual void dataDeleted() = 0;

    virtual long getNumberOfModification() const = 0;

    virtual void incrementNumberOfModification() = 0;


protected:
    virtual void notify_event(TaskEvent::UPtr& e) override {
        m_owner->notify_link(e,this);
    }
};


class BaseDataLinkIn : public BaseDataLink, public virtual DataListener, public virtual BaseDataContainer {
public:
    BaseDataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

    const std::string & getName() const { return m_name; }

    virtual ~BaseDataLinkIn() { m_owner->unregisterInputLink(this); }

    void notify_data(TaskEvent::UPtr& ev) override {
        m_owner->notify_link(ev,this);
    }

    void notify_data_deleted(BaseDataContainer* ) override	{ dataDeleted(); }
};

class BaseDataLinkOut : public BaseDataLink, public DataListener {
public:

    BaseDataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

//    const std::string & getName() const override { return m_name; }

    virtual ~BaseDataLinkOut() {
        m_owner->unregisterOutputLink(this);
    }

    void notify_data(TaskEvent::UPtr& ev) override {
        notify_event(ev);
    }

    void notify_data_deleted(BaseDataContainer* ) override	{
        dataDeleted();
    }

};

class BaseDataLinkInOut : public BaseDataLink, public DataListener,  public virtual BaseDataContainer {
public:

    BaseDataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLink(init)
    , m_callback([&](TaskEvent::UPtr&){}){}

    const std::string & getName() const { return m_name; }

    virtual void notify_event(TaskEvent::UPtr& e) override {
        m_owner->notify_link(e,this);

        for (auto it=this->m_listener.cbegin();it!=this->m_listener.cend();it++) {
            (*it)->notify_data(e);
        }

        m_callback(e);
    }

    void notify_data(TaskEvent::UPtr& ev) override {
        notify_event(ev);
//        for (auto it=this->m_listener.cbegin();it!=this->m_listener.cend();it++) {
//            (*it)->notify_data(ev);
//        }
    }

    void notify_data_deleted(BaseDataContainer* ) override {
        dataDeleted();
    }

    void setCallback(std::function<void(TaskEvent::UPtr&)> f) {
        m_callback = f;
    }

private:
    std::function<void(TaskEvent::UPtr&)> m_callback;
};





template<class T>
class DataLinkIn : public BaseDataLinkIn {
public:
    DataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_caster(CanCast::create(typeid(T)))
    , m_internalData(this)
	, m_disconnectionState(false)
	{
        init.m_owner->registerInputLink(this);
    }

    virtual ~DataLinkIn() {
        if (m_link)
            m_link->delListener(this);//Make sure the connected data forgets about me
    }

    std::string getValueString() const override {
        if (m_link) return m_link->getValueString();
        return "";
    }

    void setValueString(const char * ) override {
        //nothing to do the value will never be saved here
    }

    long getNumberOfModification() const override {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    virtual void incrementNumberOfModification() final { if (m_link) m_link->incrementNumberOfModification(); }


    inline BaseDataContainer * getLinked() const { return m_link; }

    inline bool canConnect(BaseDataContainer * l) {
        return m_caster->canCast(l->getTypeInfo());
    }

    virtual void dataDeleted() override final
    {
        TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
        notify_event(tempEvent);
		m_link = NULL;
	}

    void connect(BaseDataContainer * l) override {
        disconnect();

        if (!canConnect(l)) return;

        m_link = l;

        if (m_link) {
            m_link->addListener(this);
            TaskEvent_Connection::UPtr tempEvent = TaskEvent_Connection::create();
            notify_event(tempEvent);
        }
    }

    void disconnect() override {
        if (m_link) {
			m_disconnectionState = true;
            m_link->delListener(this);
            TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
            notify_event(tempEvent);
            m_link = NULL;
			m_disconnectionState = false;
        }
    }

    inline bool isConnected() const override { return (!m_disconnectionState) && (m_link != NULL); }


	virtual bool isValid() const override
	{
		if(isConnectedToData())
			return getLinked()->isValid();
		else
			return false;
	}


	bool isConnectedToData() const override {
        if ((m_link == NULL )|| m_disconnectionState) return false;
        if (BaseDataLinkInOut* data = dynamic_cast<BaseDataLinkInOut*>(m_link)) {
            return data->isConnectedToData();
        }
        return true;
    }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    virtual void * getValueVoid() { return m_link->getValueVoid(); }

    inline const T & getValue() const {
        return (*reinterpret_cast<const T*>(m_link->getValueVoid()));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
        return reinterpret_cast<const T*>(m_link->getValueVoid());
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer * m_link;
    CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
	bool m_disconnectionState;
};


template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    DataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL)
    , m_caster(CanCast::create(typeid(T)))
    , m_internalData(this)
	, m_disconnectionState(false)
	{
        init.m_owner->registerOutputLink(this);
    }

    virtual ~DataLinkOut() {
        if (m_link)
        {
            m_link->delListener(this);//Make sure the connected data forgets about me
            m_link->delWriter(this);
        }
    }

    bool canConnect(BaseDataContainer * l) {
        return m_caster->canCast(l->getTypeInfo());
    }

    void connect(BaseDataContainer * l) override {
        if (!canConnect(l)) return;

        m_link = l;

        if (m_link) {
            m_link->addListener(this);
            m_link->addWriter(this);
            TaskEvent_Connection::UPtr tempEvent = TaskEvent_Connection::create();
            notify_event(tempEvent);
//            T & value = *(reinterpret_cast<T*>(m_link->getValueVoid()));
        }
    }

    virtual void dataDeleted() override final {
        TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
        notify_event(tempEvent);
		m_link = NULL;
	}

    void disconnect() override {
        if (m_link) {
			m_disconnectionState = true;
            m_link->delListener(this);
            m_link->delWriter(this);
            TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
            notify_event(tempEvent);//            T & value = *(reinterpret_cast<T*>(m_link->getValueVoid()));
            m_link = NULL;
			m_disconnectionState = false;
        }
    }

    bool isConnected() const override {
        return (!m_disconnectionState) && (m_link != NULL);
    }

    bool isConnectedToData() const override {
        return isConnected();
    }

    inline BaseDataContainer * getLinked() const { return m_link; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    inline T & beginEdit() {
        return *(reinterpret_cast<T*>(m_link->getValueVoid()));
    }

    inline const T & getValue() const {
        return *(reinterpret_cast<const T*>(m_link->getValueVoid()));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
        return reinterpret_cast<const T*>(m_link->getValueVoid());
    }

    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    void endEdit() {
        return m_link->endEdit();
    }

    long getNumberOfModification() const override {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    virtual void incrementNumberOfModification() final { if (m_link) m_link->incrementNumberOfModification(); }


    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer * m_link;
    CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
};

template<class T>
class DataLinkInOut : public BaseDataLinkInOut   {
public:

    DataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_caster(CanCast::create(typeid(T)))
    , m_internalData(this)
	, m_disconnectionState(false)
	{
        init.m_owner->registerInOutputLink(this);
    }

    virtual ~DataLinkInOut() {
        if (m_link)
            m_link->delListener(this); //Make sure the connected data forgets about me
    }

    virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    bool canConnect(BaseDataContainer * l) override {
        if (l==this) return false;
        return m_caster->canCast(l->getTypeInfo());
    }

    void connect(BaseDataContainer * l) override {
        disconnect();

        if (!canConnect(l)) return;

        m_link = l;

        if (m_link) {
            m_link->addListener(this);
            TaskEvent_Connection::UPtr tempEvent = TaskEvent_Connection::create();
            notify_event(tempEvent);
            if(isValid())
            {
                TaskEvent::UPtr tempEventValidation = TaskEvent_DataValidation::create();
                notify_event(tempEventValidation);
            }
//            notify_listeners();
        }
    }

    virtual bool isValid() const
    {
        if(isConnectedToData())
            return getSourceData()->isValid();
        else
            return false;
    }

    std::string getValueString() const override {
        if (m_link) return m_link->getValueString();
        return "";
    }

    void setValueString(const char * ) override {
        //nothing to do the value will never be saved here
    }

    void disconnect() override {
        if (m_link) {
			m_disconnectionState = true;
            m_link->delListener(this);
            TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
            notify_event(tempEvent);

            TaskEvent::UPtr tempEventValidation = TaskEvent_DataInvalidation::create();
            notify_event(tempEventValidation);

            m_link = NULL;
			m_disconnectionState = false;
        }
    }

	virtual void dataDeleted() override final
	{
        TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
        notify_event(tempEvent);
        m_link = NULL;
	}

    bool isConnected() const override {
        return (!m_disconnectionState) && (m_link != NULL);
    }

    bool isConnectedToData() const override {
        if ((m_link == NULL )|| m_disconnectionState) return false;
        if (BaseDataLinkInOut* data = dynamic_cast<BaseDataLinkInOut*>(m_link)) {
            return data->isConnectedToData();
        }
        return true;
    }



    inline BaseDataContainer* getLinked() const {
        return m_link;
    }

    virtual void * getValueVoid() {
        if (m_link) return m_link->getValueVoid();
        else return NULL;
    }

	inline BaseDataContainer*  getSourceData()
	{
		if(DataLinkInOut<T>* dlio = dynamic_cast<DataLinkInOut<T>*>(m_link))
			return dlio->getSourceData();
        else
			return m_link;
    }

	inline const BaseDataContainer*  getSourceData() const
	{
		if(DataLinkInOut<T>* dlio = dynamic_cast<DataLinkInOut<T>*>(m_link))
			return dlio->getSourceData();
        else
			return m_link;
    }

    inline const T & getValue() const {
        return (*reinterpret_cast<const T*>(m_link->getValueVoid()));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
        return reinterpret_cast<const T*>(m_link->getValueVoid());
    }

    T & beginEdit() {
        return *(reinterpret_cast<T*>(m_link->getValueVoid()));
    }

    void globalEndEdit()
    {
        getSourceData()->endEdit();
    }

    void localEndEdit()
    {
        incrementNumberOfModification();
        if(checkValidityChange())
            sendValidityChange();
        TaskEvent::UPtr tempEvent = TaskEvent_Modification::create(this);
        this->notify_listeners(tempEvent);
    }

    long getNumberOfModification() const override {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    virtual void incrementNumberOfModification() final { if (m_link) m_link->incrementNumberOfModification(); }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer* m_link;
    CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
	bool m_disconnectionState;

};



}

namespace assist {

template<class T>
using DataLinkIn=core::DataLinkIn<T>;

template<class T>
using DataLinkOut=core::DataLinkOut<T>;

template<class T>
using DataLinkInOut=core::DataLinkInOut<T>;

}
