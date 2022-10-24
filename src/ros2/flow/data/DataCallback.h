#pragma once

#include <functional>
#include <ros2/flow/data/BaseData.h>

namespace ros2 {

namespace flow {

class DataCallback : public BaseData {
public:

    void setValue( const char *) override {}

    /// The trick is here, this function is called as soon as the input data changes
    /// and can then trigger the callback
    void endEdit() {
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

    const std::type_info & getTypeInfo() const override {
        return typeid(DataCallback);
    }

    std::string getValueString() const override { return ""; }

    std::string getLinkPath() const override { return ""; }

    bool isLinked() const override { return false;}

    /// Register a new callback function to this DataCallback
    void addCallback(std::function<void(void)> f) {
        m_callbacks.push_back(f);
    }

    void addInputs(std::initializer_list<BaseData*> data) {
        for(BaseData* d : data)
        {
            addInput(d);
        }
    }

    bool doAddInput(BaseData * i) override {
        if (m_data.find(i)!=m_data.cend()) return false;
        m_data.insert(i);
        return true;
    }

    bool doDelInput(BaseData * i) override {
        auto it = m_data.find(i);
        if (it==m_data.cend()) return false;
        m_data.erase(it);
        return true;
    }

    std::string getValueTypeString() const override {
        return "DataCallback";
    }

private:
    bool m_updating {false};
    std::vector<std::function<void()>> m_callbacks;
    std::set<BaseData*> m_data;

};

}

/// Import DataCallback from its private namespace into the public one.
using DataCallback=flow::DataCallback;

}
