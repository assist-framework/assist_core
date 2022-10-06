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

    bool isConnected() {
        return false;
    }

    virtual void notifyEdit() const = 0;

    virtual bool isInput() = 0 ;

    virtual bool isOutput() = 0 ;

    virtual bool canConnect(BaseDataLink * l) {
        return true;
    }

protected:
    std::string m_name;
    std::string m_help;
    Node * m_owner;
};


}
