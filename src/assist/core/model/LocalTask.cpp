#include <assist/core/model/LocalTask.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core {

void LocalTask::forceExecute() {
    std::string task_name = m_owner->getName();
    if (! m_sub_task_name.empty()) task_name += "::" + m_sub_task_name;

    helper::AdvancedTimer::stepBegin(task_name);
    m_callback();
    helper::AdvancedTimer::stepEnd(task_name);
    ++m_numberOfExecution;
}

void LocalTask::registerTaskLink(BaseLink* l, LocalTask::SPtr task) {
    m_owner->registerTaskLink(l,task);
}

void LocalTask::registerRequirementsLink(BaseLink* l, LocalTask::SPtr task) {
    m_owner->registerRequirementsLink(l,task);
}

}
