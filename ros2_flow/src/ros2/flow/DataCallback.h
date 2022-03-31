#pragma once

#include <functional>
#include <ros2/flow/BaseData.h>
#include <ros2/flow/helper/Messaging.h>

namespace ros2 {

namespace flow {

//using Base;
//using BaseData;
//using DDGNode;

class DataCallback : public DDGNode {
public:
    /// Create a DataCallback object associated with multiple Data.
    void addInputs(std::initializer_list<BaseData*> data) {
        for(BaseData* d : data)
        {
            addInput(d);
        }
    }

    /// Register a new callback function to this DataCallback
    void addCallback(std::function<void(void)> f) {
        m_callbacks.push_back(f);
    }

    /// The trick is here, this function is called as soon as the input data changes
    /// and can then trigger the callback
    void notifyEndEdit() {
        if (!m_updating)
        {
            m_updating = true;
            for (auto& callback : m_callbacks)
                callback();

            DDGNode::notifyEndEdit();
            m_updating = false;
        }
        else
        {
//            for (unsigned i=0;i<m_data.size();i++) {
//                std::cout << m_data[i]->getLinkPath() << std::endl;
//            }

            std::cerr << "A DataCallback seems to have a circular dependency, please fix it to remove this warning." << std::endl;
            m_updating = false;
        }
    }

    bool acceptInput(DDGNode * /*in*/) override { return true; }

    void addInput(DDGNode * in) override {
        if (in->canAddOutputs(this)) {
            in->addOutput(this);
//            if (flow::BaseData * d = dynamic_cast<flow::BaseData*>(in)) {
//                m_data.push_back(d);
//            }
        }
    }

    void delInput(DDGNode * in) override {
        in->delOutput(this);
    }

private:
//    std::vector <flow::BaseData*> m_data;


    bool m_updating {false};
    std::vector<std::function<void()>> m_callbacks;
};

}

/// Import DataCallback from its private namespace into the public one.
using DataCallback=flow::DataCallback;

}
