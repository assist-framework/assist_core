#include <assist/core/factory/TaskFactory.h>

namespace assist::core::factory {

static TaskFactory * s_task_instance = NULL;

TaskFactory* TaskFactory::getInstance() {
    if (s_task_instance == NULL) s_task_instance = new TaskFactory();
    return s_task_instance;
}


}
