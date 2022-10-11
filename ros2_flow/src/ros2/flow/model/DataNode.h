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
#include <ros2/flow/model/BaseNode.h>

namespace ros2::flow {

class BaseDataNode : public BaseNode, virtual public BaseData {
public:

    virtual ~BaseDataNode() {}

    virtual InternalDataContainer & internalData() = 0;
};

template<class T>
class DataNode : public BaseDataNode, virtual public BaseTData<T> {
public:

    Params<std::string> d_name;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component")) {}

    virtual ~DataNode() {
        std::cout << "DELETE DataNode" << std::endl;
        std::cout << "The node has " << m_internalData.size() << " internal data" << std::endl;
    }

    std::string getName() const override {
        return d_name.getValue();
    }

    void setName(const std::string & name) override {
        d_name.setValue(name);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    InternalDataContainer m_internalData;

};


}
