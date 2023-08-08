#include <assist/core/model/LocalTask.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core {

void LocalTask::notifyOwner(const TaskEvent::SPtr &ev) {
    m_owner->notify_event(ev);
}

std::string TaskInputs::getClassName() {
    std::string res = core::helper::NameDecoder::decodeFullClassName(typeid(*this)) + "::";

    auto t = m_task.lock();
    if (t) res += t->getName();
    else res += "invalid !!!";
    return res;
}

std::string TaskRequirements::getClassName() {
    std::string res = core::helper::NameDecoder::decodeFullClassName(typeid(*this)) + "::";

    auto t = m_task.lock();
    if (t) res += t->getName();
    else res += "invalid !!!";
    return res;
}
std::string TaskCondition::getClassName() {
    std::string res = core::helper::NameDecoder::decodeFullClassName(typeid(*this)) + "::";

    auto t = m_task.lock();
    if (t) res += t->getName();
    else res += "invalid !!!";
    return res;
}

}
