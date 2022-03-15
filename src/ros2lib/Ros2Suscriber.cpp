#include <sofa/core/ObjectFactory.h>
#include <ros2lib/Ros2Suscriber.h>

namespace sofa::ros2lib {

static int Ros2SuscriberClass = sofa::core::RegisterObject("Ros2Suscriber")
.add<Ros2Suscriber>();

}
