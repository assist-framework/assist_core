#include <ros2/flow/components/DefaultCamera.h>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow::gl {

int DefaultCameraClass = RegisterObject("DefaultCamera")
.add<DefaultCamera>();

}
