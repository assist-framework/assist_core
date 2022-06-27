#include <ros2/flow/helper/PluginRepository.h>
#include <ros2/flow/qt/QTScheduler.h>

namespace ros2::flow::qt {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    ros2::flow::helper::PluginRepository::registerPlugin("ros2_flow_qt");

    QtScheduler::qt_start();
}

}

