#include <assist/core/model/LocalTask.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core {

void LocalTask::checkRequirements() {
    bool valid = isValid();

    updateValidity();

    if (isValid()) {
        intall_tasks_on_links();

        // validation of the task
        if (!valid) {
            m_owner->notify_event(TaskEvent_TaskValidation::create());
        }
    } else {
        unintall_tasks_on_links();

        // invalidation of the task
        if (valid) {
            m_owner->notify_event(TaskEvent_TaskInvalidation::create());
        }

    }
}

}
