#pragma once

#include <functional>
#include <ros2/flow/BaseData.h>
#include <ros2/flow/helper/Messaging.h>

namespace ros2 {

namespace flow {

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
    void notifyEndEdit() override {
        if (!m_updating) {
            m_updating = true;

            for (auto& callback : m_callbacks)
                callback();

            m_updating = false;
        } else {
            std::cerr << "A DataCallback seems to have a circular dependency, please fix it to remove this warning." << std::endl;
            m_updating = false;
        }
    }

    bool acceptInput(DDGNode * /*in*/) override { return true; }  // not calling twice from the data

    void addInput(DDGNode * in) override {
        if (in->acceptOutput(this)) {
            in->addOutput(this);
        }
    }

    std::string getValueTypeString() const {
        return "DataCallback";
    }

    void delInput(DDGNode * in) override {
        in->delOutput(this);
    }

    virtual bool acceptOutput(DDGNode * /*out*/) { return false; }

    virtual void addOutput(DDGNode * /*out*/) {}

    virtual void delOutput(DDGNode * /*out*/) {}

private:
    bool m_updating {false};
    std::vector<std::function<void()>> m_callbacks;
};

}

/// Import DataCallback from its private namespace into the public one.
using DataCallback=flow::DataCallback;

}
