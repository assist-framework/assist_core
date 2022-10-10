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

class BaseDataLink;

class BaseDataNode : public BaseNode, virtual public BaseData {
public:

    virtual ~BaseDataNode() {}

    virtual bool isConnected() = 0;

    virtual InternalDataContainer & internalData() = 0;
};

template<class T>
class DataNode : public BaseDataNode, virtual public Data<T> {
public:

    Params<std::string> d_name;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component")) {
        addCallback(std::bind(&DataNode::notify_output,this));
    }

    std::string getName() const override {
        return d_name.getValue();
    }

    bool isConnected() { return m_output.size(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    void notify_link(BaseDataLink * ) override {}

private:
    std::set<BaseDataLink*> m_output;
    InternalDataContainer m_internalData;

    void notify_output() {
        for (auto it=m_output.cbegin();it!=m_output.cend();it++) {
            (*it)->notify_input();
        }
    }
};


}
