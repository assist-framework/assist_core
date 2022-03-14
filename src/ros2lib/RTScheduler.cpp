#include <ros2lib/RTScheduler.h>
#include <sofa/core/ObjectFactory.h>

namespace sofa::ros2lib {

SOFA_DECL_CLASS(RTScheduler)

int RTSchedulerClass = core::RegisterObject("RTScheduler")
.add<RTScheduler>();

}
