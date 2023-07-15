#include <assist/core/model/LocalTask.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core {

void LocalTask::notifyOwner(const TaskEvent::SPtr &ev) {
    m_owner->notify_event(ev);
}

}
