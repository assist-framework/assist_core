#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

int RTSchedulerClass = RegisterObject("RTScheduler")
.add<RTScheduler>();


int RTTestClass = RegisterObject("TEst")
.add<TestRT>();

}
