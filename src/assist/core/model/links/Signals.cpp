#include <assist/core/model/links/Signals.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/Context.h>

namespace assist::core {

void BaseSignalOut::add_task_on_event(const std::type_info & event_type, Base * node,LocalTask* t) {
    if (event_type != typeid(core::TaskEvent_Any)) {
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

void BaseSignalOut::del_task_on_event(const std::type_info & event_type, Base * i,LocalTask* t) {
    if (event_type != typeid(core::TaskEvent_Any)) {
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

void BaseSignalIn::notify_deleted(BaseConnectable * l) {
    disconnect(l);
}

void BaseSignalIn::add_task_on_event(const std::type_info & info, Base * i,LocalTask* t) {
    for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
        (*it)->add_task_on_event(info,i,t);
    }
}

void BaseSignalIn::del_task_on_event(const std::type_info &info, Base * i, LocalTask* t) {
    for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
        (*it)->del_task_on_event(info,i,t);
    }
}

void BaseSignalIn::connect(BaseConnectable * l) {
    if (l==NULL) return;
    if(!canConnect(l->getTypeInfo())) return;
    if (isConnected(l)) return;

    // This allows to connect Modification, connection and disconnection to data but could be improved.
    // canCOnnect is always true for this signals so the link will appear green in GUI but won't be created.
    if (getTypeInfo() == typeid(core::TaskEvent_Modification)
            || getTypeInfo() == typeid(core::TaskEvent_Connection) || getTypeInfo() == typeid(core::TaskEvent_Disconnection))
    {
        if (getTypeInfo() != l->getTypeInfo())
        {

            if(BaseDataNode * dc = dynamic_cast<BaseDataNode*>(l)) ;
            else
            {
                std::cerr << "Modification, connection and disconnection signal can only be connected to same signal type or DataNode" << std::endl;
                return;
            }
        }
    }

    ConnectableDeleteNotifier * data = dynamic_cast<ConnectableDeleteNotifier*>(l);
    if (data) data->addListner(this);

    m_connectedLinks.push_back(l);

    if (m_owner) m_owner->notify_connection(this);
}

void BaseSignalIn::disconnect(BaseConnectable * l) {
    if(!l) return;

    for (unsigned i=0;i<m_connectedLinks.size();i++) {
        if (m_connectedLinks[i] == l) {
            ConnectableDeleteNotifier * data = dynamic_cast<ConnectableDeleteNotifier*>(l);
            if (data) data->delListner(this);

            if (m_owner) m_owner->notify_disconnection(this);
            m_connectedLinks.erase(m_connectedLinks.begin()+i);

            return;
        }
    }
}

void BaseSignalIn::save_connection(core::helper::TreeElement::SPtr root) {
    for(BaseConnectable* sig : getLinked()) {
        helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

//                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
//                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
//                connection->insertEndChild(src);
//                connection->insertEndChild(dst);
        root->insertEndChild(connection);

        connection->setAttribute("src_id", getOwner()->getId());
        connection->setAttribute("src_pin", getName());
        connection->setAttribute("src_type", getType());

        if (BaseParameter * dlc = dynamic_cast<BaseParameter*>(sig)) {
            if (auto owner = dynamic_cast<BaseNode*>(dlc->getOwner())) {
                connection->setAttribute("dst_id",owner->getId());
                connection->setAttribute("dst_pin",sig->getName());
                connection->setAttribute("dst_type","out");
            }
        } else if (BaseDataLinkInOut * dlio = dynamic_cast<BaseDataLinkInOut*>(sig)) {
            connection->setAttribute("dst_id",dlio->getOwner()->getId());
            connection->setAttribute("dst_pin",sig->getName());
            connection->setAttribute("dst_type","inout");
        } else if (BaseDataNode * dc = dynamic_cast<BaseDataNode*>(sig)) {
            connection->setAttribute("dst_id",dc->getId());
            connection->setAttribute("dst_type","data");
        } else if (BaseSignalOut * so = dynamic_cast<BaseSignalOut*>(sig)) {
            BaseNode * node = dynamic_cast<BaseNode *>(so->getOwner());
            if (node) {
                connection->setAttribute("dst_id",node->getId());
                connection->setAttribute("dst_pin",sig->getName());
                connection->setAttribute("dst_type","signalout");
            } else {
                std::cerr << "Cannot save link to a signal that is not owned by a node !" << std::endl;
            }
        }
    }
}

}

