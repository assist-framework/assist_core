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

namespace ros2::flow {

class InternalDataContainer {
public:
    class InternalData {
    public:
        virtual ~InternalData() {}
    };

    template<class T>
    inline std::shared_ptr<T> getInternalData() {
        size_t hash = typeid (T).hash_code();
        return std::reinterpret_pointer_cast<T>(m_internalData[hash]);
    }

    template<class T>
    inline void setInternalData(std::shared_ptr<T> val) {
        size_t hash = typeid (T).hash_code();
        m_internalData[hash] = val;
    }

private:
    std::map<size_t,std::shared_ptr<InternalData> > m_internalData;
};


class Node;

class BaseParameter : public InternalDataContainer {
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

    virtual void setValue(const std::string & ) = 0;

    virtual std::string getValueString() = 0;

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

    void setValue(const std::string & v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> m_value;
    }

    Params(const InitData & init)
    : BaseParameter(init.m_name, init.m_help,init.m_object)
    , m_value(init.m_value) {}

    const T & getValue() const { return m_value; }

    std::string getValueString() override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

private:
    T m_value;
};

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
                data->setValue(value);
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

class TaskNode;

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

class BaseDataNode : public Node {
public:

    class NodeDataLinkIn : public BaseDataLink {
    public:
        NodeDataLinkIn(const InitLink & init) : BaseDataLink(init) {}

        void notifyEdit() const override {}

        bool isInput() override { return true; }

        bool isOutput() override { return false; }

    };

    class NodeDataLinkOut : public BaseDataLink {
    public:
        NodeDataLinkOut(const InitLink & init) : BaseDataLink(init) {}

        void notifyEdit() const override {}

        bool isInput() override { return true; }

        bool isOutput() override { return false; }

    };

    BaseDataNode()
    : m_input(BaseDataLink::InitLink("in","Input data",this))
    , m_output(BaseDataLink::InitLink("out","Output data",this)) {}

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

    void notifyEdit() {
//        for (auto it=m_output.cbegin();it!=m_output.cend();it++) {
//            (*it)->notifyEdit();
//        }
    }

    bool isInput() { return true; }

    bool isOutput() { return true; }

    bool isInputConnected() { return true; }

    bool isOutputConnected() { return true; }

    BaseDataLink * getInputLink() { return &m_input; }

    BaseDataLink * getOutputLink() { return &m_output; }

private:
//    std::set<BaseDataLink*> m_output;
    std::vector<std::function<void()> > m_callbacks;
    NodeDataLinkIn m_input;
    NodeDataLinkOut m_output;

};

template<class T>
class DataNode : public BaseDataNode {
public:

    const T & getValue() const { return m_value; }

private:
    T m_value;
};

//template<class T>
//class DataLink : public BaseDataLink {
//public:

//    DataLink(const BaseDataLink::InitDataLink & init)
//    : BaseDataLink(init.m_name, init.m_help,init.m_object)
//    , m_value(NULL) {}

//    const T * getValue() {
//        if (m_value==NULL) return NULL;
//        return m_value->getValue();
//    }

//    void connect(DataNode<T> * d) { m_value = d; }

//    void disconnect(DataNode<T> * d) { m_value = NULL; }

//private:
//    DataNode<T> * m_value;
//};


class TaskNode : public Node {
private:
    std::set<BaseDataLink*> m_input;
    std::set<BaseDataLink*> m_output;

public:
    inline typename BaseDataLink::InitLink initLink(BaseDataLink *, const char * name, const char * help) {
        return typename BaseDataLink::InitLink(name,help,this);
    }

    virtual void execute() = 0;

    const std::set<BaseDataLink*> & getInput() const { return m_input; }

    const std::set<BaseDataLink*> & getOutput() const { return m_output; }

    void notifyEdit(const BaseDataLink * ) {

    }

    void registerInput(BaseDataLink * l) { m_input.insert(l); }

    void registerOutput(BaseDataLink * l) { m_output.insert(l); }

};

template<class T>
class DataLinkIn : public BaseDataLink {
public:
    DataLinkIn(const BaseDataLink::InitLink & init) : BaseDataLink(init) {
        if (TaskNode * owner = dynamic_cast<TaskNode*>(init.m_owner))
            owner->registerInput(this);
    }

    void notifyEdit() const override {
//        this->m_owner->notifyEdit(this);
    }

    bool isInput() override { return true; }

    bool isOutput() override { return false; }
};

template<class T>
class DataLinkOut : public BaseDataLink {
public:
    DataLinkOut(const BaseDataLink::InitLink & init) : BaseDataLink(init) {
        if (TaskNode * owner = dynamic_cast<TaskNode*>(init.m_owner))
            owner->registerOutput(this);
    }

    void notifyEdit() const override {
//        this->m_owner->notifyEdit(this);
    }

    bool isInput() override { return false; }

    bool isOutput() override { return true; }
};

}
