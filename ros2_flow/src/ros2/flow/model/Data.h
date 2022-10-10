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

namespace ros2::flow {

/// This is the parent class once we know the contained data
/// Inherited components are Params and DataNode
template<class T>
class Data : virtual public BaseData {
public:

    Data() : m_value(T()) {}

    Data(const T & v) : m_value(v) {}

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

    inline void endEdit() {
        for (unsigned i=0;i<this->m_callbacks.size();i++)
            this->m_callbacks[i]();
    }

    inline T & beginEdit() { return m_value; }

    inline const T & getValue() const { return m_value; }

protected:
    T m_value;
};

}
