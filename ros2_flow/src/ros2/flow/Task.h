#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>

#include <ros2/flow/BaseObject.h>

namespace ros2::flow {


template<class T>
class DataNode : public BaseObject {
public:

    const T * getValue() { return &m_value; }

private:
    T m_value;
};

class BaseTask;

class BaseDataLink {
public:

    BaseDataLink(const std::string & name, const std::string & help, BaseTask * o);

    class InitDataLink {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseTask * m_object;

        InitDataLink(const std::string & name, const std::string & help, BaseTask * o)
        : m_name(name),  m_help(help), m_object(o) {}
    };

};

template<class T>
class DataLink : public BaseDataLink {
public:

    DataLink(const BaseDataLink::InitDataLink & init)
    : BaseDataLink(init.m_name, init.m_help,init.m_object)
    , m_value(NULL) {}

    const T * getValue() {
        if (m_value==NULL) return NULL;
        return m_value->getValue();
    }

    void connect(DataNode<T> * d) { m_value = d; }

    void disconnect(DataNode<T> * d) { m_value = NULL; }

private:
    DataNode<T> * m_value;
};


class BaseTask : public BaseObject {
private:

    std::set<BaseDataLink*> m_input;
    std::set<BaseDataLink*> m_output;

public:
    template<class T>
    inline typename DataLink<T>::InitDataLink addInput(DataLink<T> *, const char * name, const char * help) {
        return typename DataLink<T>::InitDataLink(name,help,this);
    }


    virtual void execute() = 0;

};




}
