#include <ros2/flow/components/RTScheduler.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow {

int TestTaskClass = RegisterObject("TestTask")
.add<RTScheduler>();

int DataSchedulerClass = RegisterObject("RTScheduler")
.add<DataNode<DataRTScheduler> >();


int DataIntClass = RegisterObject("Int")
.add<DataNode<int> >();

}
