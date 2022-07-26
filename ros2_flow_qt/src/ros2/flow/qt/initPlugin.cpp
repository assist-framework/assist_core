#include <ros2/flow/helper/PluginRepository.h>
#include <ros2/flow/qt/QTScheduler.h>
#include <ros2/flow/helper/Scheduler.h>

namespace ros2::flow::qt {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    static int * qt_plugin;

    ros2::flow::helper::Scheduler::addCleanup(qt_plugin,[=](){
        ros2::flow::qt::QtScheduler::qt_stop();
    });
}


//static void destroyPlugin(void) __attribute__((destructor));
//static void destroyPlugin(void) {
////    std::cout << "DESTROY " << std::endl;
//    ros2::flow::qt::QtScheduler::qt_stop();
//}

}

