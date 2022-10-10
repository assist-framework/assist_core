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

class LinkOption {
public:

    typedef enum {
        IN = 1<<0,
        OUT = 1<<1,
        REQUIRED = 1<<2,
    } LINK_OPTION;
};

class BaseNode;

/// Small class allowing to store internal data (Node,Params,DataNode inherit from that)
/// InternalData may be created by any other process (gui,visual,...) and stored in the object
/// Then can be accessed by providing a class template getInternalData<T> and data associated to class T will be returned (warning it may be null)
/// The data are stored as smart pointer so that when the object is deleted data are also automatically deleted
///
class InternalDataContainer {
public:
    class InternalData {
    public:
        virtual ~InternalData() {}
    };

    template<class T>
    inline std::shared_ptr<T> get() {
        size_t hash = typeid (T).hash_code();
        return std::reinterpret_pointer_cast<T>(m_internalData[hash]);
    }

    template<class T>
    inline void set(std::shared_ptr<T> val) {
        size_t hash = typeid (T).hash_code();
        m_internalData[hash] = val;
    }

private:
    std::map<size_t,std::shared_ptr<InternalData> > m_internalData;
};


/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
///
class BaseData {
public:

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual ~BaseData(){}

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

    virtual InternalDataContainer & internalData() = 0;

protected:
    std::vector<std::function<void()> > m_callbacks;

};

/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : virtual public BaseData {
public:
    BaseParameter(const std::string & name, const std::string & help, BaseNode * o);

    class InitParams {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseNode * m_owner;

        InitParams(BaseParameter * p, const std::string & name, const std::string & help, BaseNode * o);
    };

    std::string getName() const {
        return m_name;
    }

    std::string getHelp() const {
        return m_help;
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    std::string m_name;
    std::string m_help;
    BaseNode * m_owner;
    InternalDataContainer m_internalData;
};

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink {
public:

    class InitLink {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseNode * m_owner;

        InitLink(BaseDataLink * l,const std::string & name, const std::string & help, BaseNode * o);
    };

    BaseDataLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

    const std::string & getName() const { return m_name; }

    virtual bool isConnected() = 0;

    virtual bool canConnect(BaseData * l) = 0;

    virtual void connect(BaseData * l) = 0;

    inline bool isInput() { return hasOption(LinkOption::IN); }

    inline bool isOutput() { return hasOption(LinkOption::OUT); }

    inline LinkOption::LINK_OPTION getOption() { return m_option; }

    inline void setOption(int op) { m_option = (LinkOption::LINK_OPTION) op; }

    inline void addOption(LinkOption::LINK_OPTION op) {
        m_option = (LinkOption::LINK_OPTION) ((int) m_option | (int) op);
    }

    inline bool hasOption(LinkOption::LINK_OPTION op) { return m_option & op; }

    inline InternalDataContainer & internalData() { return m_internalData; }

    void notify_input();

protected:
    std::string m_name;
    std::string m_help;
    BaseNode * m_owner;
    LinkOption::LINK_OPTION m_option;
    InternalDataContainer m_internalData;
};


}
