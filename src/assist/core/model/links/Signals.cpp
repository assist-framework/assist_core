#include <assist/core/model/links/Signals.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/Context.h>

namespace assist::core {

void BaseSignalOut::add_task_on_event(const std::type_info & event_type, BaseConnectable * node,LocalTask* t) {
    if (event_type != typeid(TaskEvent_Any)) {
        if (! acceptEventType(event_type)) {
            std::cerr << "Cannot add signal " << core::helper::NameDecoder::decodeFullName(event_type) << " on signal " <<
                (getOwner()->getName() + ":" + this->getName() + ":"+ core::helper::NameDecoder::decodeFullName(getTypeInfo())) <<
                " for task " << t->getName() << std::endl;
            return;
        }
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

void BaseSignalOut::del_task_on_event(const std::type_info & event_type, BaseConnectable * i,LocalTask* t) {
    if (event_type != typeid(TaskEvent_Any)) {
        if (! acceptEventType(event_type)) {
            std::cerr << "Cannot del signal " << core::helper::NameDecoder::decodeFullName(event_type) << " on signal " <<
                         core::helper::NameDecoder::decodeFullName(getTypeInfo()) << std::endl;
            return;
        }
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

void BaseSignalIn::notify_deleted(ConnectableDeleteNotifier * l) {
    if (auto c = dynamic_cast<BaseConnectable*>(l)) {
        delInput(c);
    }
}

void BaseSignalIn::add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) {
    for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
        (*it)->add_task_on_event(info,i,t);
    }
}

void BaseSignalIn::del_task_on_event(const std::type_info &info, BaseConnectable * i, LocalTask* t) {
    for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
        (*it)->del_task_on_event(info,i,t);
    }
}

inline bool hasSignal(const std::type_info & type, core::BaseDataContainer* data) {
    for (auto it = data->getOutputSignals().cbegin();it!=data->getOutputSignals().cend();it++) {
        if (type == (*it)->getTypeInfo()) {
            return true;
        }
    }

    return false;
}

bool BaseSignalIn::canAddInput(BaseConnectable * l) {
    if (l == NULL) return false;

    if (getTypeInfo() == typeid(TaskEvent_Any)) {
        return dynamic_cast<core::BaseSignalOut*>(l) != NULL ||
               dynamic_cast<core::BaseDataContainer*>(l) != NULL;
    } else if (auto data = dynamic_cast<core::BaseDataContainer*>(l)) {
        for (auto it = data->getOutputSignals().cbegin();it!=data->getOutputSignals().cend();it++) {
            if (getTypeInfo() == (*it)->getTypeInfo()) {
                return true;
            }
        }
        return false;
    } else if (getTypeInfo() == l->getTypeInfo()) {
        return true;
    }

    return false;
}

void BaseSignalIn::addInput(BaseConnectable * l) {
    if (l==NULL) return;
    if (hasInput(l)) return;


    std::set<BaseConnectable*> toConnect;

    if (auto data = dynamic_cast<core::BaseDataContainer*>(l)) {
        // This allows to connect Modification, connection and disconnection to data but could be improved.
        // canCOnnect is always true for this signals so the link will appear green in GUI but won't be created.

        if (getTypeInfo() == typeid(TaskEvent_Any)) {
            if (dynamic_cast<core::BaseSignalOut*>(l) != NULL && dynamic_cast<core::BaseDataContainer*>(l) != NULL) return;

            for (auto it = data->getOutputSignals().cbegin();it!=data->getOutputSignals().cend();it++) {
                toConnect.insert((*it).get());
            }
        } else {
            for (auto it = data->getOutputSignals().cbegin();it!=data->getOutputSignals().cend();it++) {
                if (getTypeInfo() == (*it)->getTypeInfo()) {
                    toConnect.insert((*it).get());
                }
            }
        }
    } else if (getTypeInfo() == typeid(TaskEvent_Any)) {
        toConnect.insert(l);
    } else if (getTypeInfo() == l->getTypeInfo()) {
        toConnect.insert(l);
    }

    if (! toConnect.empty()) {
        ConnectableDeleteNotifier * data = dynamic_cast<ConnectableDeleteNotifier*>(l);
        if (data) data->addListner(this);

        m_connectedLinks.push_back(l);

        if (m_owner) {
            for (auto it = toConnect.cbegin();it!=toConnect.cend();it++) {
                m_owner->notify_connection(this,(*it));
            }
        }
    }
}

void BaseSignalIn::delInput(BaseConnectable * l) {
    if(!l) return;

    for (unsigned i=0;i<m_connectedLinks.size();i++) {
        if (m_connectedLinks[i] == l) {
            ConnectableDeleteNotifier * data = dynamic_cast<ConnectableDeleteNotifier*>(l);
            if (data) data->delListner(this);

            if (m_owner) m_owner->notify_disconnection(this,l);
            m_connectedLinks.erase(m_connectedLinks.begin()+i);

            return;
        }
    }
}

}

