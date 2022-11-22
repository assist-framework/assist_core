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

#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/Params.h>

namespace ros2::flow {

//class Connectable {
//public:
//
//    virtual ~Connectable() {}
//
//    virtual InternalDataContainer & internalData() = 0;
//
//    virtual const std::type_info & getTypeInfo() const = 0;
//};

//template<class T>
//class ConnectableT : public  BaseTDataContainer<T> {
//public:
//
//	ConnectableT() : BaseTDataContainer(T()) {}
//
//	ConnectableT(const T & v) : BaseTDataContainer(v) {}
//
//};


class BaseDataNode : public BaseNode, virtual public BaseDataContainer {
public:

    virtual ~BaseDataNode() {}

    virtual InternalDataContainer & internalData() = 0;

    virtual const std::type_info & getTypeInfo() const = 0;

};

template<class T>
class DataNode : public BaseDataNode, virtual public BaseTDataContainer<T> {
public:

    Params<std::string> d_name;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component")) {}

    virtual ~DataNode() {}

    std::string getName() const override {
        return d_name.getValue();
    }

    void setName(const std::string & name) override {
        d_name.setValue(name);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

private:
    InternalDataContainer m_internalData;

};


}
