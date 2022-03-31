#include <ros2/flow/gl/VisualFactory.h>

namespace ros2::flow::gl {

static VisualFactory * s_factory = NULL;

VisualFactory * VisualFactory::getFactory() {
    if (s_factory == NULL) s_factory = new VisualFactory();
    return s_factory;
}

}
