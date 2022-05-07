#include <ros2/flow/Context.h>

namespace ros2::flow {

static BaseContext * s_root = NULL;

BaseContext * BaseContext::getRootContext() {
    return s_root;
}

void BaseContext::setRootContext(BaseContext *c) {
    s_root = c;
}

}
