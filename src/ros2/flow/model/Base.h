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

    template<class KEY,class CLASS = KEY>
    inline KEY * get() {
        size_t hash = typeid(KEY).hash_code();
        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) return NULL;
        return reinterpret_cast<CLASS*>(it->second.get());
    }

    template<class T>
    inline void set(InternalData * ptr) {
        size_t hash = typeid (T).hash_code();

        m_internalData[hash] = std::shared_ptr<InternalData>(ptr);
    }

    template<class KEY,class CLASS = KEY, class... ARGS>
    inline CLASS * get_or_create(ARGS... args) {
        size_t hash = typeid (KEY).hash_code();

        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) {
            CLASS * ptr = new CLASS(args...);
            m_internalData[hash] = std::shared_ptr<InternalData>(ptr);
            return ptr;
        }

        return reinterpret_cast<CLASS*>(it->second.get());
    }

    unsigned size() const { return m_internalData.size(); }

private:
    std::map<size_t,std::shared_ptr<InternalData> > m_internalData;
};




/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
///
class BaseDataContainer {
public:

    class Listener {
    public:
        virtual void notify() = 0;
    };

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual ~BaseDataContainer(){}

    inline void addListener(Listener * l) { m_listener.insert(l); }

    inline void delListener(Listener * l) { m_listener.erase(l); }

    virtual void endEdit() {
        for (auto it=m_listener.cbegin();it!=m_listener.cend();it++)
            (*it)->notify();
    }

    virtual InternalDataContainer & internalData() = 0;

protected:
    std::set<Listener*> m_listener;

};

/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : virtual public BaseDataContainer {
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



private:
    std::string m_name;
    std::string m_help;
    BaseNode * m_owner;

};

/// This is the parent class once we know the contained data
/// Inherited components are Params and DataNode
/// This is necessary to get common class for widgets
template<class T>
class BaseTDataContainer : virtual public BaseDataContainer {
public:

    BaseTDataContainer() : m_value(T()) {}

    BaseTDataContainer(const T & v) : m_value(v) {}

    void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

    std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    inline T & beginEdit() { return m_value; }

    inline const T & getValue() const { return m_value; }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

protected:
    T m_value;
};

}
