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


/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
///
class BaseData {
public:

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual ~BaseData(){}
};

/// This is the parent class once we know the contained data
///
template<class T>
class Data : virtual public BaseData {
public:

//    Data() : m_value(T()) {}

//    Data(const T & v) : m_value(v) {}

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

    virtual T & beginEdit() = 0;//{ return m_value; }

    virtual const T & getValue() const =0;//{ return m_value; }

    virtual void endEdit() = 0;

//private:
//    T m_value;
};

}
