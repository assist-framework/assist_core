#pragma once

#include <ros2/flow/data/BaseData.h>
#include <iostream>
#include <ros2/flow/BaseObject.h>
#include <map>
#include <ros2/flow/data/DataFileName.h>
#include <ros2/flow/type/vector.h>
#include <ros2/flow/type/RigidTypes.h>
#include <ros2/flow/gl/VisualModel.h>

namespace ros2::flow::gl {

class DataListObject {
public:

    DataListObject() {}

    friend std::istream& operator >> ( std::istream& in, DataListObject & ) { return in; }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const DataListObject &) { return out; }

    const std::set<flow::BaseObject*> & getObjects() const { return m_objects; }

    void insert(flow::BaseObject * obj) { m_objects.insert(obj); }

    void erase(flow::BaseObject * obj) { m_objects.erase(obj); }

private:
    std::set<flow::BaseObject*> m_objects;

};

}
