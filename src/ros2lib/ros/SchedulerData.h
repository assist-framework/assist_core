#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/DataCallback.h>


namespace sofa::ros2qt {

class SchedulerData {
public:

    SchedulerData() {}

    friend std::istream& operator >> ( std::istream& in, SchedulerData & /*d*/) { return in; }

    friend std::ostream& operator << ( std::ostream& out, const SchedulerData & /*d*/) { return out; }
};

}
