#include <assist/core/factory/TaskFactory.h>

namespace assist::core {

TaskFactory * TaskFactory::getInstance() {
    static TaskFactory s_taskFactory;
    return &s_taskFactory;
}

int task_factory = ObjectFactory::register_factory<core::TaskNode>(TaskFactory::getInstance());

}
