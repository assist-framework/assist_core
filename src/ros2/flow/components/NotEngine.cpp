#include <ros2/flow/components/NotEngine.h>
#include <ros2/flow/ObjectFactory.h>

#include <thread>
#include <chrono>

namespace ros2::flow
{

int NotEngineClass = RegisterObject("NotEngine")
		.add<NotEngine>();

}