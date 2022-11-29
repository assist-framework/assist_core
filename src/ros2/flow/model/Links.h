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

#include <ros2/flow/model/DataNode.h>

namespace ros2::flow {

class LinkOption {
public:

    typedef enum {
        REQUIRED = 1<<0,
    } LINK_OPTION;
};

class TaskNode;

class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink {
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
    , m_owner(init.m_owner) {}

    virtual ~BaseDataLink() {}

    const std::string & getName() const { return m_name; }

    virtual bool isConnected() = 0;

    virtual bool canConnect(BaseDataContainer * l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual BaseDataContainer * getLinked() const = 0;

    virtual void disconnect() = 0;

    virtual bool isSatisfied() const = 0;

    inline LinkOption::LINK_OPTION getOption() { return m_option; }

    inline void setOption(int op) { m_option = (LinkOption::LINK_OPTION) op; }

    inline void addOption(LinkOption::LINK_OPTION op) {
        m_option = (LinkOption::LINK_OPTION) ((int) m_option | (int) op);
    }

    inline bool hasOption(LinkOption::LINK_OPTION op) const { return m_option & op; }

    inline InternalDataContainer & internalData() { return m_internalData; }

    virtual const std::type_info & getTypeInfo() const = 0;

protected:
    std::string m_name;
    std::string m_help;
    TaskNode * m_owner;
    LinkOption::LINK_OPTION m_option;
    InternalDataContainer m_internalData;
};


class BaseDataLinkIn : public BaseDataLink, public BaseDataContainer::Listener {
public:
    BaseDataLinkIn(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

    void notify_data_change() override;

protected:
    void notify_task();
};

template<class T>
class DataLinkIn : public BaseDataLinkIn {
public:
    DataLinkIn(const BaseDataLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL) {
        init.registerInputLink(this);
    }

    virtual ~DataLinkIn() {}

    inline BaseDataContainer * getLinked() const { return m_link; }

    inline bool canConnect(BaseDataContainer * l) {
        return dynamic_cast<DataNode<T>*>(l);
    }

    inline void connect(BaseDataContainer * l) override {
        m_link = dynamic_cast<DataNode<T>*>(l);
        m_link->addListener(this);
    }

    void disconnect() override {
        if (m_link)
            m_link->delListener(this);

        m_link = NULL;

        notify_task();
    }

    bool isSatisfied() const {
        if (hasOption(LinkOption::REQUIRED) && m_link == NULL) return false;
        return true;
    }

    inline bool isConnected() override { return m_link != NULL; }


    const std::type_info & getTypeInfo() const { return typeid(T); }

    const DataNode<T>* operator->() {
        return m_link;
    }

private:
	DataNode<T> * m_link;
};

class BaseDataLinkOut : public BaseDataLink {
public:

    BaseDataLinkOut(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

};

template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    DataLinkOut(const BaseDataLink::InitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL){
        init.registerOutputLink(this);
    }

    virtual ~DataLinkOut() {}

    bool canConnect(BaseDataContainer * l) {
        return dynamic_cast<DataNode<T>*>(l);
    }

    void connect(BaseDataContainer * l) override {
        m_link = dynamic_cast<DataNode<T>*>(l);
    }

    bool isSatisfied() const {
        if (hasOption(LinkOption::REQUIRED) && m_link == NULL) return false;
        return true;
    }

    void disconnect() override {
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



class BaseDataLinkInOut : public BaseDataLink, public BaseDataContainer::Listener, public virtual BaseDataContainer{
public:

    BaseDataLinkInOut(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

	inline InternalDataContainer & internalData() { return BaseDataLink::internalData(); }

    void notify_data_change() override
    {
        notify_task();
        BaseDataContainer::endEdit();
    };

protected:
    void notify_task();

};


template<class T>
class DataLinkInOut : public BaseDataLinkInOut, public virtual  BaseTConnectable<T> {
public:

    DataLinkInOut(const BaseDataLink::InitLink & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL){
        init.registerInOutputLink(this);
    }


    virtual ~DataLinkInOut() {}

    bool canConnect(BaseDataContainer * l) override {
        if (l==this) return false;

        return dynamic_cast<BaseTConnectable<T>*>(l);
    }

    void connect(BaseDataContainer * l) override {
        disconnect();

        m_link = dynamic_cast<BaseTConnectable<T>*>(l);

        if (m_link)
            m_link->addListener(this);
    }

    bool isSatisfied() const {
        if (hasOption(LinkOption::REQUIRED) && m_link == NULL) return false;
        return true;
    }

    void disconnect() override {
        if (m_link)
            m_link->delListener(this);

        m_link = NULL;
    }

    bool isConnected() override {
        return m_link != NULL;
    }

    inline BaseDataContainer* getLinked() const {
        return m_link;
    }

    const std::type_info & getTypeInfo() const {
        return typeid(T);
    }

    const BaseTConnectable<T>* operator->() {
        return m_link;
    }

    std::string getValueString() const override {
        if (m_link == NULL) {
            std::ostringstream ss;
            ss << getValue();
            return ss.str();
        } else {
            return m_link->getValueString();
        }
    }

    void setValueString(const char * str) {
        std::string line(str);
        std::stringstream ss(line);
        ss >> beginEdit();
        BaseDataContainer::endEdit();
    }

    inline T & beginEdit() override {
        disconnect();

        return m_local_value;
    }

    inline const T & getValue() const override {
        if (m_link == NULL) return m_local_value;
        else return m_link->getValue();
    }

	inline void setValue(const T & v) override {
		beginEdit() = v;
        endEdit();
	}

private:
	BaseTConnectable<T>* m_link;
    T m_local_value;
};


}
