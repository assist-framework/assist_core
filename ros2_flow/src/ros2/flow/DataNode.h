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
class DataNode : public BaseDataNode, public Data<T> {
public:

    void endEdit() override {

    }

};


}
