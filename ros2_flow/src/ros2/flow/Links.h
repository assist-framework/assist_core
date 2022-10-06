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
    , m_owner(init.m_owner) {

    }

    const std::string & getName() { return m_name; }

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


template<class T>
class DataLinkIn : public BaseDataLink {
public:
    DataLinkIn(const BaseDataLink::InitLink & init)
    : BaseDataLink(init)
    , m_link(NULL) {
//        if (TaskNode * owner = dynamic_cast<TaskNode*>(init.m_owner))
//            owner->registerInput(this);
    }

//        void notifyEdit() const override {
//    //        this->m_owner->notifyEdit(this);
//        }

    bool isInput() override { return true; }

    bool isOutput() override { return false; }

    T * getValue() { return m_link; }

    inline bool canConnect(BaseDataLink * l) override;

    inline void connect(BaseDataLink * l) override;

    bool isConnected() override {
        return m_link != NULL;
    }

private:
    T * m_link;
};

template<class T>
class DataLinkOut : public BaseDataLink {
public:
    DataLinkOut(const BaseDataLink::InitLink & init)
    : BaseDataLink(init) {
//        if (TaskNode * owner = dynamic_cast<TaskNode*>(init.m_owner))
//            owner->registerOutput(this);
    }

//        void notifyEdit() const override {
//    //        this->m_owner->notifyEdit(this);
//        }

    bool isInput() override { return false; }

    bool isOutput() override { return true; }

    inline bool canConnect(BaseDataLink * l) override;

    inline void connect(BaseDataLink * l) override;

    bool isConnected() override {
        return false;
    }

};


template<class T>
inline bool DataLinkIn<T>::canConnect(BaseDataLink * l) { return true; }

template<class T>
inline void DataLinkIn<T>::connect(BaseDataLink * l) {  }

template<class T>
inline bool DataLinkOut<T>::canConnect(BaseDataLink * l) { return true; }

template<class T>
inline void DataLinkOut<T>::connect(BaseDataLink * l) {  }

}
