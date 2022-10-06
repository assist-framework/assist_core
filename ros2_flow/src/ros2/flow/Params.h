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

#include <ros2/flow/Base.h>


namespace ros2::flow {

class Node;

/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : virtual public BaseData, public InternalDataContainer {
public:
    BaseParameter(const std::string & name, const std::string & help, Node * o);

    class InitDataLink {
    public:
        const std::string m_name;
        const std::string m_help;
        Node * m_object;

        InitDataLink(const std::string & name, const std::string & help, Node * o)
        : m_name(name),  m_help(help), m_object(o) {}
    };

    std::string getName() const {
        return m_name;
    }

    std::string getHelp() const {
        return m_help;
    }

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

private:
    std::string m_name;
    std::string m_help;
    Node * m_owner;
    std::vector<std::function<void()> > m_callbacks;
};



template<class T>
class Params : public Data<T>, virtual public BaseParameter  {
public:

    class InitData {
    public:
        const std::string m_name;
        const std::string m_help;
        Node * m_object;
        T m_value;

        InitData(const std::string & name, const std::string & help, Node * o)
        : m_name(name),  m_help(help), m_object(o) {}

        InitData(T v, const std::string & name, const std::string & help, Node * o)
        : m_name(name),  m_help(help), m_object(o), m_value(v) {}
    };

    Params(const InitData & init)
    : BaseParameter(init.m_name, init.m_help,init.m_object)
    , m_value(init.m_value) {}

    void endEdit() override {

    }

    T & beginEdit() override { return m_value; }

    const T & getValue() const override { return m_value; }

private:
    T m_value;
};


}
