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
class BaseLink : public virtual Base {
public:

    class InitLink {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseLinkContainer * m_owner;

        InitLink(const std::string & name, const std::string & help, BaseLinkContainer * o)
        : m_name(name),  m_help(help), m_owner(o) {}
	};

//    BaseLink() {}

	BaseLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

    const std::string & getName() const { return m_name; }

    BaseLinkContainer * getOwner() { return m_owner; }

    inline InternalDataContainer & internalData() { return m_internalData; }


protected:
    std::string m_name;
    std::string m_help;
    BaseLinkContainer * m_owner;

    InternalDataContainer m_internalData;
};

class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink : public BaseLink {
public:

    BaseDataLink(const BaseLink::InitLink & init)
    : BaseLink(init)
    , m_onConnect(std::bind(&BaseDataLink::default_callback_connection,this))
    , m_onDisconnect(std::bind(&BaseDataLink::default_callback_connection,this)) {}

    virtual ~BaseDataLink() = default;

    virtual bool isConnected() = 0;

    virtual bool canConnect(BaseDataContainer * l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual BaseDataContainer * getLinked() const = 0;

    virtual void disconnect() = 0;

    virtual void linkDeleted() = 0;

    void set_callback_onConnect(std::function<void()> f) { m_onConnect = f; }

    void set_callback_onDisconnect(std::function<void()> f) { m_onDisconnect = f; }

protected:
    void notify_task() { m_owner->notify_link(this); }

    void default_callback_connection() {}
    std::function<void()> m_onConnect;
    std::function<void()> m_onDisconnect;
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

    std::function<void()> m_callback;
};

template<class T>
class DataLinkIn : public BaseDataLinkIn {
public:
    DataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL) {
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

    long getNumberOfModification() const {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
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
            notify_task();
            m_onConnect();
        }
    }

    void disconnect() override {
        if (m_link) {
            m_link->delListener(this);
            m_link = NULL;
            notify_task();
            m_onDisconnect();
        }
    }

    void linkDeleted() override {
        m_link = NULL;
    }

    inline bool isConnected() override { return m_link != NULL; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    const DataLinkIn<T>* operator->() { return this; }

    virtual void * getValueVoid() { return m_link->getValueVoid(); }

    inline const T & getValue() const {
        return (*reinterpret_cast<T*>(m_link->getValueVoid()));
    }

private:
    BaseDataContainer * m_link;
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
    , m_link(NULL) {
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
        return dynamic_cast<DataNode<T>*>(l);
    }

    void connect(BaseDataContainer * l) override {
        m_link = dynamic_cast<DataNode<T>*>(l);

        if (m_link) {
            m_link->addListener(this);
            m_link->addWriter(this);
            notify_task();
            m_onConnect();
        }
    }

    void disconnect() override {
        if (m_link) {
            m_link->delListener(this);
            m_link->delWriter(this);
            m_link = NULL;
            notify_task();
            m_onDisconnect();
        }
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
//        this->notify_listeners(); //why twice ?
    }

    void notify_data_deleted() override {
        linkDeleted();
    }

protected:
    void notify_task() {
        m_owner->notify_link(this);
        this->notify_listeners();
    }

};


template<class T>
class DataLinkInOut : public BaseDataLinkInOut   {
public:

    DataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL) {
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

        if (m_link) {
            m_link->addListener(this);
            notify_task();
            m_onConnect();
        }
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
            m_link->delListener(this);
            m_link = NULL;
            notify_task();
            m_onDisconnect();
        }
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

    virtual void * getValueVoid() {
        if (m_link) return m_link->getValueVoid();
        else return NULL;
    }

    //modification of data in in/out do not trigger any child as it is supposed to be initiated by the initial data
    //we then provide access to the data but with a different API
    inline T & getEditingValue() {
        return (*reinterpret_cast<T*>(m_link->getValueVoid()));
    }

    inline const T & getValue() const {
        return (*reinterpret_cast<T*>(m_link->getValueVoid()));
    }

//    //the value is currently edited all the links will be notified by the (initial) data modification
//    //here we can modify the data while executing task but the is no need to perform another endedit
//    inline void setValue(const T & v) {
//        if (m_link)
//            *reinterpret_cast<T*>(m_link->getValueVoid()) = v;
//        else
//            std::cerr << "Error cannot edit the value as the in/out link is not connected" << std::endl;
////		beginEdit() = v;
//    }

    inline long getNumberOfModification() const {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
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
