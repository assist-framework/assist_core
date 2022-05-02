#pragma once

#include <memory>
#include <ros2/flow/BaseObject.h>

namespace ros2::flow {

class Context {
public:

    static Context * getRootContext();

    static void setRootContext(Context * c);

    virtual BaseObject::SPtr getObject(std::string name) = 0;

};

}
