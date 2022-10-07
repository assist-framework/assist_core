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

#include <ros2/flow/Params.h>


namespace ros2::flow {

class Node;

class BaseDataLink : public InternalDataContainer {
public:

    class InitLink {
    public:
        const std::string m_name;
        const std::string m_help;
        Node * m_owner;

        InitLink(const std::string & name, const std::string & help, Node * o)
        : m_name(name),  m_help(help), m_owner(o) {}
    };

    BaseDataLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

    const std::string & getName() const { return m_name; }

    virtual bool isConnected() = 0;

//    virtual void notifyEdit() const = 0;

    virtual bool isInput() = 0 ;

    virtual bool isOutput() = 0 ;

    virtual bool canConnect(BaseDataLink * l) = 0;

    virtual void connect(BaseDataLink * l) = 0;

protected:
    std::string m_name;
    std::string m_help;
    Node * m_owner;
};

class BaseInputLink;
class BaseOutputLink;

class BaseInputLink : public BaseDataLink {
public:

    BaseInputLink(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual const BaseOutputLink * getConnectedOutput() const = 0;

    bool isConnectedTo(const BaseOutputLink * l) const { return getConnectedOutput() == l; }

};

class BaseOutputLink : public BaseDataLink {
public:

    BaseOutputLink(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual const std::set<const BaseInputLink *> & getConnectedInputs() const = 0;

    bool isConnectedTo(const BaseInputLink * l) const {
        return getConnectedInputs().find(l) != getConnectedInputs().cend();
    }
};

template<class T>
class DataLinkIn;

template<class T>
class DataLinkOut;

template<class T>
class DataLinkIn : public BaseInputLink {
public:
    DataLinkIn(const BaseDataLink::InitLink & init)
    : BaseInputLink(init)
    , m_link(NULL) {}

    bool isInput() override { return true; }

    bool isOutput() override { return false; }

    DataLinkOut<T> * getLink() { m_link; }

    inline bool canConnect(BaseDataLink * l) override;

    inline void connect(BaseDataLink * l) override;

    bool isConnected() override { return m_link != NULL; }

    const BaseOutputLink * getConnectedOutput() const override { return m_link; }

private:
    DataLinkOut<T> * m_link;
};

template<class T>
class DataLinkOut : public BaseOutputLink {
public:
    DataLinkOut(const BaseDataLink::InitLink & init)
    : BaseOutputLink(init) {}

    bool isInput() override { return false; }

    bool isOutput() override { return true; }

    inline bool canConnect(BaseDataLink * l) override;

    inline void connect(BaseDataLink * l) override;

    bool isConnected() override { return m_connected.size(); }

    const std::set<DataLinkIn<T>*> & getConnections() { return m_connected; }

    const std::set<const BaseInputLink *> & getConnectedInputs() const override { return *((std::set<const BaseInputLink*>*) &m_connected); }

private:
    std::set<DataLinkIn<T>*> m_connected;
};


template<class T>
inline bool DataLinkIn<T>::canConnect(BaseDataLink * l) {
    if (l->isInput()) return false;

    return true;
}

template<class T>
inline void DataLinkIn<T>::connect(BaseDataLink * l) {
    auto out = dynamic_cast<DataLinkOut<T>*>(l);

    if (out) {
        if (this->m_link == out) return;
        out->connect(this);
        this->m_link = out;
    } else std::cerr << getName() << " cannot connect to " << l->getName() << std::endl;
}

template<class T>
inline bool DataLinkOut<T>::canConnect(BaseDataLink * l) {
    if (l->isOutput()) return false;

    return true;
}

template<class T>
inline void DataLinkOut<T>::connect(BaseDataLink * l) {
    DataLinkIn<T> * in = dynamic_cast<DataLinkIn<T> *>(l);
    if (in) {
        if (m_connected.find(in)!=m_connected.cend()) return; //already connceted
        m_connected.insert(in);
        in->connect(this);
    } else std::cerr << getName() << " cannot connect to " << l->getName() << std::endl;
}

}
