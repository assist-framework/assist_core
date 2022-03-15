#include <sofa/core/ObjectFactory.h>
#include <ros2lib/Ros2Publisher.h>

namespace sofa::ros2lib {

static int Ros2PublisherClass = sofa::core::RegisterObject("Ros2Publisher")
.add<Ros2Publisher>();

}
