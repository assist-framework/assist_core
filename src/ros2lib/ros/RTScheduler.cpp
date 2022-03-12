#include <ros2lib/ros/RTScheduler.h>
#include <sofa/core/ObjectFactory.h>

namespace sofa::ros2qt {

SOFA_DECL_CLASS(RTScheduler)

int RTSchedulerClass = core::RegisterObject("RTScheduler")
.add<RTScheduler>();

}
