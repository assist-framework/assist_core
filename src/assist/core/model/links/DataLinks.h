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
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink : public BaseLink {
public:

    BaseDataLink(const BaseLink::InitLink & init)
    : BaseLink(init) {}

    virtual ~BaseDataLink() = default;

    virtual bool isConnected() = 0;

    virtual bool canConnect(BaseDataContainer * l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual BaseDataContainer * getLinked() const = 0;

    virtual void disconnect() = 0;

    virtual void linkDeleted() = 0;

};


class BaseDataLinkIn : public BaseDataLink, public BaseDataContainer::Listener, public virtual BaseDataContainer {
public:
    BaseDataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLink(init)
    , m_callback(std::bind(&BaseDataLinkIn::notify_task,this)) {}

    inline InternalDataContainer & internalData() { return BaseLink::internalData(); }

    const std::string & getName() const { return m_name; }

    virtual ~BaseDataLinkIn() { m_owner->unregisterInputLink(this); }

    void notify_data_change() override { m_callback(); }

    void notify_data_deleted() override	{ linkDeleted(); }

    void callback_onChange(std::function<void()> f) { m_callback = f; }

protected:
    void notify_task() { m_owner->notify_link(this); }

    std::function<void()> m_callback;
};

template<class T>
class DataLinkIn : public BaseDataLinkIn, public virtual ReadableT<T> {
public:
    DataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_onConnect(std::bind(&DataLinkIn<T>::notify_task,this))
    , m_onDisconnect(std::bind(&DataLinkIn<T>::notify_task,this)) {
        init.m_owner->registerInputLink(this);
    }

    virtual ~DataLinkIn() {
		if (m_link)
			m_link->delListener(this);//Make sure the connected data forgets about me
	}

    inline BaseDataContainer * getLinked() const { return m_link; }

    inline bool canConnect(BaseDataContainer * l) {
		return utils::canCast<T>(l->getTypeInfo());
	}

	void connect(BaseDataContainer * l) override {
		disconnect();

		m_link = l;

        if (m_link) {
			m_link->addListener(this);
            m_onConnect();// by default call notify task on new connections
        }
    }

    void disconnect() override {
        if (m_link) {
            m_link->delListener(this);
            m_link = NULL;
            m_onDisconnect();// by default call notify task on new connections
        }
    }

    void linkDeleted() override {
        m_link = NULL;
	}

    inline bool isConnected() override { return m_link != NULL; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    const DataLinkIn<T>* operator->() { return this; }

    virtual void * getValueVoid() { return m_link->getValueVoid(); }

	virtual inline const T & getValue() const override {
		return (*reinterpret_cast<T*>(m_link->getValueVoid()));
	}

    void callback_onConnect(std::function<void()> f) { m_onConnect = f; }

    void callback_onDisconnect(std::function<void()> f) { m_onDisconnect = f; }

private:
    BaseDataContainer * m_link;
    std::function<void()> m_onConnect;
    std::function<void()> m_onDisconnect;
};

class BaseDataLinkOut : public BaseDataLink, public BaseDataContainer::Listener {
public:

    BaseDataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

//    const std::string & getName() const override { return m_name; }

    virtual ~BaseDataLinkOut() {
        m_owner->unregisterOutputLink(this);
    }

    void notify_data_change() override {}

	void notify_data_deleted() override	{
		linkDeleted();
	}
};

template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    DataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL){
        init.m_owner->registerOutputLink(this);
    }

    virtual ~DataLinkOut() {
		if (m_link)
            m_link->delListener(this);//Make sure the connected data forgets about me
	}

    bool canConnect(BaseDataContainer * l) {
        return dynamic_cast<DataNode<T>*>(l);
    }

    void connect(BaseDataContainer * l) override {
        m_link = dynamic_cast<DataNode<T>*>(l);

		if (m_link)
			m_link->addListener(this);

	}

//    bool isSatisfied() const {
//        if (hasOption(LinkOption::REQUIRED) && m_link == NULL) return false;
//        return true;
//    }

    void disconnect() override {
		if (m_link)
			m_link->delListener(this);

		m_link = NULL;
    }

	void linkDeleted() override {
		m_link = NULL;
	}

    bool isConnected() override {
        return m_link != NULL;
    }

    inline BaseDataContainer * getLinked() const { return m_link; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    DataNode<T>* operator->() {
        return m_link;
    }

private:
    DataNode<T>* m_link;
};



class BaseDataLinkInOut : public BaseDataLink, public BaseDataContainer::Listener,  public virtual BaseDataContainer {
public:

    BaseDataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

    const std::string & getName() const { return m_name; }

    inline InternalDataContainer & internalData() { return BaseLink::internalData(); }

    void notify_data_change() override {
        notify_task();
        BaseDataContainer::endEdit();
    }

    void notify_data_deleted() override {
		linkDeleted();
	}


protected:
    void notify_task() {
        m_owner->notify_link(this);
        endEdit();
    }

};


template<class T>
class DataLinkInOut : public virtual WritableT<T>, public virtual BaseDataLinkInOut   {
public:

    DataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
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

        return utils::canCast<T>(l->getTypeInfo());
    }

    void connect(BaseDataContainer * l) override {
        disconnect();

        m_link = l;

        if (m_link)
            m_link->addListener(this);

        notify_task();

    }

//    bool isSatisfied() const {
//		bool satisfied = !hasOption(LinkOption::REQUIRED) || (hasOption(LinkOption::REQUIRED) && (m_link != NULL));

//		if(!satisfied) return false;

//		BaseDataLink * linkPointer = dynamic_cast<BaseDataLink*> (m_link);
//		if(linkPointer) //If it is a link, check if it itself connected
//			satisfied &= linkPointer->isSatisfied();
//        return satisfied;
//    }

    void disconnect() override {
        if (m_link)
            m_link->delListener(this);

        m_link = NULL;

		notify_task();
	}

	void linkDeleted() override {
		m_link = NULL;
	}

    bool isConnected() override {
        return m_link != NULL;
    }

    inline BaseDataContainer* getLinked() const {
        return m_link;
    }

    DataLinkInOut<T>* operator->() {
        return this;
    }

	virtual void * getValueVoid()
	{
		return m_link->getValueVoid();
	}


	virtual inline T & beginEdit() override {

		return (*reinterpret_cast<T*>(m_link->getValueVoid()));
    }

    virtual inline const T & getValue() const override {
        return (*reinterpret_cast<T*>(m_link->getValueVoid()));
    }

	virtual inline void setValue(const T & v) override {
		beginEdit() = v;
	}

private:
	BaseDataContainer* m_link;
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
