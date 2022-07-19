#pragma once

#include <functional>
#include <ros2/flow/data/BaseData.h>

namespace ros2 {

namespace flow {

class DataCallback : public BaseData::DataListener {
public:

//    DataCallback() {}

//    virtual ~DataCallback() {
//        for (auto it=m_data.cbegin();it!=m_data.cend();it++)
//            (*it)->delListener(this);
//    }

    void notifyDelete() override {
//        m_data.erase(data);
    }

    void addInput(BaseData* data) {
//        if (m_data.find(data) != m_data.cend()) return;

//        m_data.insert(data);
        data->addListener(this);
    }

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

//    bool acceptInput(DDGNode * /*in*/) override { return true; }

//    bool acceptOutput(DDGNode * /*out*/) override { return false; }

//    std::string getValueTypeString() const { return "DataCallback"; }

private:
    bool m_updating {false};
//    std::set<BaseData*> m_data;
    std::vector<std::function<void()>> m_callbacks;
};

}

/// Import DataCallback from its private namespace into the public one.
using DataCallback=flow::DataCallback;

}
