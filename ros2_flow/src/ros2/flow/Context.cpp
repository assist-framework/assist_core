#include <ros2/flow/Context.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>


namespace ros2::flow {

static Context * s_root = NULL;

Context * Context::getRootContext() {
    return s_root;
}

void Context::setRootContext(Context *c) {
    s_root = c;
}



}
