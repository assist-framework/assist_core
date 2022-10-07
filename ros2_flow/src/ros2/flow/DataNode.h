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
#include <ros2/flow/Links.h>

namespace ros2::flow {

/// Main class for dataNode
class BaseDataNode : public Node, virtual public BaseData {
public:

    virtual BaseInputLink * getInputLink() = 0;

    virtual BaseOutputLink * getOutputLink() = 0;

//    BaseDataNode()
//    : m_input(BaseDataLink::InitLink("in","Input data",this))
//    , m_output(BaseDataLink::InitLink("out","Output data",this)) {}

//    void addCallback(std::function<void()> f) {
//        m_callbacks.push_back(f);
//    }

//    void notifyEdit() {
////        for (auto it=m_output.cbegin();it!=m_output.cend();it++) {
////            (*it)->notifyEdit();
////        }
//    }

//    bool isInput() { return true; }

//    bool isOutput() { return true; }

    bool isInputConnected() { return getInputLink()->isConnected(); }

    bool isOutputConnected() { return getOutputLink()->isConnected(); }

//private:
//    std::vector<std::function<void()> > m_callbacks;
};

template<class T>
class DataNode : public BaseDataNode, public Data<T> {
public:

    DataNode()
    : m_input(BaseDataLink::InitLink("in","input data link",this))
    , m_output(BaseDataLink::InitLink("out","output data link",this)) {}

    void endEdit() override {
        for (auto it=m_output.getConnections().cbegin();it!=m_output.getConnections().cend();it++) {

        }
    }

    BaseInputLink * getInputLink() override { return &m_input; }

    BaseOutputLink * getOutputLink() override { return &m_output; }

    T & beginEdit() override { return *reinterpret_cast<T*>(this); }

    const T & getValue() const override { return *reinterpret_cast<const T*>(this); }

private:
    DataLinkIn<T> m_input;
    DataLinkOut<T> m_output;
};


}
