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
    };

    BaseDataLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

    virtual ~BaseDataLink() {}

    const std::string & getName() const { return m_name; }

    virtual bool isConnected() = 0;

    virtual bool canConnect(BaseDataNode * l) = 0;

    virtual void connect(BaseDataNode * l) = 0;

    virtual void disconnect(BaseDataNode * l) = 0;

    virtual bool isInput() const = 0;

    virtual bool isOutput() const = 0;

    inline LinkOption::LINK_OPTION getOption() { return m_option; }

    inline void setOption(int op) { m_option = (LinkOption::LINK_OPTION) op; }

    inline void addOption(LinkOption::LINK_OPTION op) {
        m_option = (LinkOption::LINK_OPTION) ((int) m_option | (int) op);
    }

    inline bool hasOption(LinkOption::LINK_OPTION op) { return m_option & op; }

    inline InternalDataContainer & internalData() { return m_internalData; }

    virtual const std::type_info & getTypeInfo() const = 0;

protected:
    std::string m_name;
    std::string m_help;
    TaskNode * m_owner;
    LinkOption::LINK_OPTION m_option;
    InternalDataContainer m_internalData;
};


class BaseDataLinkIn : public BaseDataLink {
public:
    BaseDataLinkIn(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual BaseDataNode * getLink() const = 0;

    void notify_input();

    bool isInput() const override { return true; }

    bool isOutput() const override { return false; }

};

template<class T>
class DataLinkIn : public BaseDataLinkIn, public DataNode<T>::Listener {
public:
    DataLinkIn(const BaseDataLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL) {
        init.registerInputLink(this);
    }

    virtual ~DataLinkIn() {}

    inline DataNode<T> * getLink() { m_link; }

    inline bool canConnect(BaseDataNode * l) {
        return dynamic_cast<DataNode<T>*>(l);
    }

    inline void connect(BaseDataNode * l) override {
        m_link = dynamic_cast<DataNode<T>*>(l);
        m_link->addListener(this);
    }

    void disconnect(BaseDataNode * l) override {
        if (m_link == l) {
            m_link->delListener(this);
            m_link = NULL;
        }
    }

    inline bool isConnected() override { return m_link != NULL; }

    void notify() {
        //this->m_owner->notify(this);
    }

    const T * getValue() const {
        if (! m_link) {
            std::cerr << "Trying to access link that is not connected !!!! " << std::endl;
            return NULL;
        }
        return m_link->getValue();
    }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    BaseDataNode * getLink() const override { return m_link; }

private:
    DataNode<T> * m_link;
};

class BaseDataLinkOut : public BaseDataLink {
public:

    BaseDataLinkOut(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual const std::set<BaseDataNode*> & getLinks() const = 0;

    bool isInput() const override { return false; }

    bool isOutput() const override { return true; }

};

template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    DataLinkOut(const BaseDataLink::InitLink & init)
    : BaseDataLinkOut(init) {
        init.registerOutputLink(this);
    }

    virtual ~DataLinkOut() {}

    bool canConnect(BaseDataNode * l) {
        return dynamic_cast<DataNode<T>*>(l);
    }

    void connect(BaseDataNode * l) override {
        auto link = dynamic_cast<DataNode<T>*>(l);
        if (link) m_links.insert(link);
    }

    void disconnect(BaseDataNode * l) override {
        DataNode<T>* link = dynamic_cast<DataNode<T>*>(l);
        if (link) m_links.erase(link);
    }

    bool isConnected() override { return m_links.size(); }

    void exec(std::function<void(T&)> f) {
        for (auto it=m_links.cbegin();it!=m_links.cend();it++) {
            f((*it)->beginEdit());
            (*it)->endEdit();
        }
    }
//    T * beginEdit() {
//        if (! m_link) {
//            std::cerr << "Trying to access link that is not connected !!!! " << std::endl;
//            return NULL;
//        }

//        return &m_link->beginEdit();
//    }

//    void endEdit() {
//        if (! m_link) {
//            std::cerr << "Trying to access link that is not connected !!!! " << std::endl;
//            return ;
//        }

//        return m_link->endEdit();
//    }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    const std::set<BaseDataNode*> & getLinks() const override {
        return *((std::set<BaseDataNode*>*) &m_links);
    }

private:
    std::set<DataNode<T>*> m_links;
};

}
