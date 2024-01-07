#include <assist/core/model/LocalTask.h>
#include <assist/core/model/TaskNode.h>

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
std::string TaskCondition::getClassName() {
    std::string res = core::helper::NameDecoder::decodeFullClassName(typeid(*this)) + "::";

    auto t = m_task.lock();
    if (t) res += t->getName();
    else res += "invalid !!!";
    return res;
}


void BaseSignalOut::add_task_on_event(const std::type_info * event_type, Base * node,LocalTask* t) {
    if (! acceptEventType(event_type)) {
        std::cerr << "Cannot add signal " << core::helper::NameDecoder::decodeFullName(*event_type) << std::endl;
        return;
    }

    auto & installed_tasks = m_tasks_exec[node];

    //test if the tasks already exist
    for (unsigned i=0;i<installed_tasks.size();i++) {
        if (installed_tasks[i]==t) return;
    }

    //add the task in the correct order
    unsigned pos_id = 0;
    //search for the if where to put the task
    while (pos_id<installed_tasks.size()) {
        if (installed_tasks[pos_id]->getExecId() > t->getExecId())
            break;
        pos_id++;
    }

    //reserve space for task
    installed_tasks.push_back(NULL);

    //shift all tasks right in the vector
    //note that this loop is not executed if the task is the last one
    for (unsigned i=installed_tasks.size()-1;i>pos_id;i--) {
        installed_tasks[i]=installed_tasks[i-1];
    }

    //add the task at the correct location
    installed_tasks[pos_id] = t;
}

void BaseSignalOut::del_task_on_event(const std::type_info * event_type, Base * i,LocalTask* t) {
    if (! acceptEventType(event_type)) {
        std::cerr << "Cannot del signal " << core::helper::NameDecoder::decodeFullName(*event_type) << std::endl;
        return;
    }

    auto it2 = m_tasks_exec.find(i);
    if (it2 == m_tasks_exec.cend()) return;

    std::vector<BaseLocalTask*> & installed_tasks = it2->second;

    //remove the task sptr
    for (int i=installed_tasks.size()-1;i>=0;i--) {
        if (installed_tasks[i] == t) {
            installed_tasks.erase(installed_tasks.cbegin()+i);
        }
    }

    if (installed_tasks.empty())
        m_tasks_exec.erase(it2);
}

}
