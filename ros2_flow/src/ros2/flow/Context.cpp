#include <ros2/flow/Context.h>

namespace ros2::flow {

ros2::flow::Context * s_root = NULL;

ros2::flow::Context * Context::getRootContext() {
    if (s_root == NULL) s_root = new Context();
    return s_root;
}

}
