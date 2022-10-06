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

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class Node : public InternalDataContainer {
    friend class BaseData;

    template<class U> friend class New;

private:
    std::set<BaseParameter *> m_setParams;//must be declared first because it is used in the constructor of data
    std::string m_className;
    std::string m_templateName;
public:


    class InternalStreamOut {
    public:
        InternalStreamOut(Node * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (m_object->d_printLog.getValue()) std::cout << str;
            m_object->stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        Node * m_object;
        bool m_empty;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(Node * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamErr & operator<<(const T & str) {
            std::cerr << str;
            m_object->stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        Node * m_object;
        bool m_empty;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(Node * owner) : m_object(owner) {}

        friend void operator<<(InternalStreamOut & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            if (endl.m_object->d_printLog.getValue()) std::cout << std::endl;
        }

        friend void operator<<(InternalStreamErr & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            std::cerr << std::endl;
        }

        const std::string getLog() const {
            return m_object->stream.str();
        }

        void writeEndline() const {
            m_object->stream << std::endl;
        }

        void clear() const {
            m_object->stream = std::stringstream();
        }

        unsigned size() const {
            return m_object->stream.str().length();
        }

    private:
        Node * m_object;
    };

public:
    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    Params<std::string> d_name;
    Params<bool> d_printLog;

    Node()
    : sout(this)
    , serr(this)
    , sendl(this)
    , d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, true, "printLog", "Print the log of the component on terminal")) {}

    virtual ~Node() {}

    std::string getName() const {
        return d_name.getValue();
    }

    virtual const std::set<BaseParameter *> & getParams() const {
        return m_setParams;
    }

    std::string getPathName() {
        return getName();
    }

    template<class T>
    inline typename Params<T>::InitData initParams(Params<T> * /*data*/, const T v, const char * name, const char * help) {
        return typename Params<T>::InitData(v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitData initParams(Params<T> * /*data*/, const char * name, const char * help) {
        return typename Params<T>::InitData(name,help,this);
    }

    virtual void setAttribute(const char * name, const char * value) {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            BaseParameter * data = *it;

            if (data->getName() == std::string(name)) {
                data->setValueString(value);
                return;
            }
        }

        std::cerr << "Error the data " << name << " does not exist in " << getClassName() << std::endl;
    }

    BaseParameter * findData(const std::string & name) {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            BaseParameter * data = *it;

            if (data->getName() == name) return data;
        }

        return NULL;
    }

    inline std::string getClassName() const {
        return m_className;
    }

    inline std::string getTemplateName() const {
        return m_templateName;
    }

    void registerParam(BaseParameter * d) {
        m_setParams.insert(d);
    }

//    void unregisterDataLink(BaseData * d);

protected:
    std::stringstream stream;
};

}
