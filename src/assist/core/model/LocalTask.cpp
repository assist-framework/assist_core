#include <assist/core/model/LocalTask.h>
#include <assist/core/model/nodes/TaskNode.h>

namespace assist::core {

//void LocalTask::notify_task_invalidate() {
//    m_owner->signal_task_invalidation.notify_event(this);
//}


//void LocalTask::notify_task_validate() {
//    m_owner->signal_task_validation.notify_event(this);
//}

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
//std::string TaskCondition::getClassName() {
//    std::string res = core::helper::NameDecoder::decodeFullClassName(typeid(*this)) + "::";

//    auto t = m_task.lock();
//    if (t) res += t->getName();
//    else res += "invalid !!!";
//    return res;
//}




}
