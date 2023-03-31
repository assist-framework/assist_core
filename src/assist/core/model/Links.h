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

//class LinkOption {
//public:

//    typedef enum {
//        REQUIRED = 1<<0,
//        NO_CALLBACK = 1<<1,
//        AT_LEAST_ONE = 1<<2,
//    } LINK_OPTION;

//	friend LINK_OPTION operator| (const LinkOption::LINK_OPTION first, const LinkOption::LINK_OPTION second)
//	{
//		return (LinkOption::LINK_OPTION) ((int) first | (int) second);
//	}

//};

class TaskNode;

class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink : public virtual Base {
public:

    class InitLink {
    public:
        const std::string m_name;
        const std::string m_help;
        TaskNode * m_owner;

        InitLink(const std::string & name, const std::string & help, TaskNode * o)
        : m_name(name),  m_help(help), m_owner(o) {}

        void registerInputLink(BaseDataLinkIn * l) const;

        void registerOutputLink(BaseDataLinkOut * l) const;

        void registerInOutputLink(BaseDataLinkInOut * l) const;
    };

    BaseDataLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner)
//	, m_option((LinkOption::LINK_OPTION)  0)
    {}

    virtual ~BaseDataLink() {}

    const std::string & getName() const { return m_name; }

    const TaskNode*  getOwner() const { return m_owner; }

    virtual bool isConnected() = 0;

    virtual bool canConnect(BaseDataContainer * l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual BaseDataContainer * getLinked() const = 0;

    virtual void disconnect() = 0;

    virtual void linkDeleted() = 0;

//    virtual bool isSatisfied() const = 0;

//    inline LinkOption::LINK_OPTION getOption() { return m_option; }

//    inline void setOption(int op) { m_option = (LinkOption::LINK_OPTION) op; }

//    inline void addOption(LinkOption::LINK_OPTION op) {
//        m_option =  m_option | op;
//    }

//    inline bool hasOption(LinkOption::LINK_OPTION op) const { return m_option & op; }

    inline InternalDataContainer & internalData() { return m_internalData; }

//    virtual const std::type_info & getTypeInfo() const = 0;

protected:
    std::string m_name;
    std::string m_help;
    TaskNode * m_owner;
//    LinkOption::LINK_OPTION m_option;
    InternalDataContainer m_internalData;
};


class BaseDataLinkIn : public BaseDataLink, public BaseDataContainer::Listener, public virtual BaseDataContainer{
public:
    BaseDataLinkIn(const BaseDataLink::InitLink & init)
    : BaseDataLink(init)
    , m_callback(std::bind(&BaseDataLinkIn::notify_task,this)) {}

	inline InternalDataContainer & internalData() { return BaseDataLink::internalData(); }

    virtual ~BaseDataLinkIn();

	void notify_data_change() override;
	void notify_data_deleted() override
	{
		linkDeleted();
	}

    void callback_onChange(std::function<void()> f) {
        m_callback = f;
    }

protected:
    void notify_task();
    std::function<void()> m_callback;
};

template<class T>
class DataLinkIn : public virtual ReadableT<T>, public BaseDataLinkIn {
public:
    DataLinkIn(const BaseDataLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_onConnect(std::bind(&DataLinkIn<T>::notify_task,this))
    , m_onDisconnect(std::bind(&DataLinkIn<T>::notify_task,this)) {
        init.registerInputLink(this);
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

//    bool isSatisfied() const {
//        if (hasOption(LinkOption::REQUIRED|LinkOption::AT_LEAST_ONE) && m_link == NULL) return false;
//        return true;
//    }

    inline bool isConnected() override { return m_link != NULL; }


    const std::type_info & getTypeInfo() const { return typeid(T); }

    const DataLinkIn<T>* operator->() {
        return this;
    }

	virtual void * getValueVoid()
	{
		return m_link->getValueVoid();
	}


	virtual inline const T & getValue() const override {
		return (*reinterpret_cast<T*>(m_link->getValueVoid()));
	}

    void callback_onConnect(std::function<void()> f) {
        m_onConnect = f;
    }

    void callback_onDisconnect(std::function<void()> f) {
        m_onDisconnect = f;
    }

private:
    BaseDataContainer * m_link;
    std::function<void()> m_onConnect;
    std::function<void()> m_onDisconnect;
};

class BaseDataLinkOut : public BaseDataLink, public BaseDataContainer::Listener {
public:

    BaseDataLinkOut(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual ~BaseDataLinkOut();

    void notify_data_change() override {}

	void notify_data_deleted() override	{
		linkDeleted();
	}
};

template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    DataLinkOut(const BaseDataLink::InitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL){
        init.registerOutputLink(this);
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



class BaseDataLinkInOut :  public BaseDataContainer::Listener, public virtual BaseDataLink, public virtual BaseDataContainer{
public:

    BaseDataLinkInOut(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

	inline InternalDataContainer & internalData() { return BaseDataLink::internalData(); }

    void notify_data_change() override
    {
        notify_task();
        BaseDataContainer::endEdit();
    };

	void notify_data_deleted() override
	{
		linkDeleted();
	}


protected:
    void notify_task();

};


template<class T>
class DataLinkInOut : public virtual WritableT<T>, public virtual BaseDataLinkInOut   {
public:

    DataLinkInOut(const BaseDataLink::InitLink & init)
    : BaseDataLink(init)
    , BaseDataLinkInOut(init)
    , m_link(NULL)
    {
        init.registerInOutputLink(this);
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
