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

namespace ros2::flow {

class Node;

class BaseParameter {
public:
    BaseParameter(const std::string & name, const std::string & help, Node * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}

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

    virtual void setValue(const char * ) = 0;

private:

    std::string m_name;
    std::string m_help;
    Node * m_owner;
};



template<class T>
class Params : public BaseParameter {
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

    void setValue(const char * v) {
        std::string line(v);
        std::stringstream ss(line);
        ss >> m_value;
    }

    Params(const InitData & init)
    : BaseParameter(init.m_name, init.m_help,init.m_object)
    , m_value(init.m_value) {}

    const T & getValue() const { return m_value; }

private:
    T m_value;
};

class Node {
    friend class BaseData;

    template<class U> friend class New;

private:
    std::set<BaseParameter *> m_vecParams;//must be declared first because it is used in the constructor of data
    std::string m_className;
    std::string m_templateName;
public:

    Params<std::string> d_name;
    Params<bool> d_printLog;

    Node()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, true, "printLog", "Print the log of the component on terminal")) {}

    virtual ~Node();

    virtual void init() {}

    std::string getName() const {
        return d_name.getValue();
    }

    virtual const std::set<BaseParameter *> & getDataFields() const {
        return m_vecParams;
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
        for (auto it = getDataFields().cbegin(); it != getDataFields().cend(); it++) {
            BaseParameter * data = *it;

            if (data->getName() == std::string(name)) {
                data->setValue(value);
                return;
            }
        }

        std::cerr << "Error the data " << name << " does not exist in " << getClassName() << std::endl;
    }

    BaseParameter * findData(const std::string & name) {
        for (auto it = getDataFields().cbegin(); it != getDataFields().cend(); it++) {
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

//    void registerDataLink(BaseData * d);

//    void unregisterDataLink(BaseData * d);


};

template<class T>
class DataNode : public Node {
public:

    const T & getValue() const { return m_value; }

private:
    T m_value;
};

class BaseTask;

class BaseDataLink : public BaseParameter {
public:
    BaseDataLink(const std::string & name, const std::string & help, Node * o)
    : BaseParameter(name,help,o) {}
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


class BaseTask : public Node {
private:
    std::set<BaseDataLink*> m_input;
    std::set<BaseDataLink*> m_output;

    class InternalStreamOut {
    public:
        InternalStreamOut(BaseTask * owner) : m_object(owner), m_empty(true) {}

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
        BaseTask * m_object;
        bool m_empty;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(BaseTask * owner) : m_object(owner), m_empty(true) {}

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
        BaseTask * m_object;
        bool m_empty;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(BaseTask * owner) : m_object(owner) {}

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
        BaseTask * m_object;
    };

public:
    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    template<class T>
    inline typename DataLink<T>::InitDataLink addInput(DataLink<T> *, const char * name, const char * help) {
        return typename DataLink<T>::InitDataLink(name,help,this);
    }

    BaseTask()
    : sout(this)
    , serr(this)
    , sendl(this)
    {}

    virtual void execute() = 0;

protected:

    std::stringstream stream;

};




}
