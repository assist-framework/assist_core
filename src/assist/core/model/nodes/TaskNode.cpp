#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/Context.h>

namespace assist::core {


std::weak_ptr<BaseDataLinkIn> TaskNode::getInputLink(const std::string & name) {
    return getObjectFromName(name,m_links_input);
}

std::weak_ptr<BaseDataLinkOut> TaskNode::getOutputLink(const std::string & name) {
    return getObjectFromName(name,m_links_output);
}

std::weak_ptr<BaseDataLinkInOut> TaskNode::getInOutputLink(const std::string & name) {
    return getObjectFromName(name,m_links_inoutput);
}

std::weak_ptr<BaseSignalIn> TaskNode::getInputSignal(const std::string & name) {
    return getObjectFromName(name,m_links_signal_in);
}

std::weak_ptr<BaseDataListInput> TaskNode::getDataListInput(const std::string & name) {
    return getObjectFromName(name,m_links_listinput);
}

void TaskNode::registerDataOut(BaseDataOut * l) {
    for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterConnectable(l);

    m_data_out.push_back(l->createShared());
    l->setOwner(this);
}

void TaskNode::registerInputLink(BaseDataLinkIn * l) {
    for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterConnectable(l);

    m_links_input.push_back(l->createShared());
    l->setLinkOwner(this);
}

void TaskNode::registerOutputLink(BaseDataLinkOut * l) {
    for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterConnectable(l);

    m_links_output.push_back(l->createShared());
    l->setLinkOwner(this);
}

void TaskNode::registerInOutputLink(BaseDataLinkInOut * l) {
    for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterConnectable(l);

    m_links_inoutput.push_back(l->createShared());
    l->setLinkOwner(this);
}

void TaskNode::registerInputSignal(BaseSignalIn * l) {
    for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterConnectable(l);

    m_links_signal_in.push_back(l->createShared());
    l->setLinkOwner(this);
}

void TaskNode::registerListInput(BaseDataListInput * l) {
    for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterConnectable(l);

    m_links_listinput.push_back(l->createShared());
    l->setLinkOwner(this);
}

void TaskNode::unregisterDataOut(BaseDataOut * l) {
    for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
        if ((*it).get() == l) {
            m_data_out.erase(it);
            return;
        }
    }

}

void TaskNode::unregisterInputLink(BaseDataLinkIn * l) {
    for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
        if ((*it).get() == l) {
            m_links_input.erase(it);
            return;
        }
    }

}

void TaskNode::unregisterOutputLink(BaseDataLinkOut * l) {
    for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
        if ((*it).get() == l) {
            m_links_output.erase(it);
            return;
        }
    }
}

void TaskNode::unregisterInOutputLink(BaseDataLinkInOut * l) {
    for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
        if ((*it).get() == l) {
            m_links_inoutput.erase(it);
            return;
        }
    }
}

void TaskNode::unregisterInputSignal(BaseSignalIn * l) {
    for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
        if ((*it).get() == l) {
            m_links_signal_in.erase(it);
            return;
        }
    }
}

void TaskNode::unregisterListInput(BaseDataListInput * l) {
    for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
        if ((*it).get() == l) {
            m_links_listinput.erase(it);
            return;
        }
    }
}

BaseConnectable * TaskNode::getConnectable(const std::string & name, const std::string & type) {
    if (type == std::string("INPUT")) {
        if (auto l = getInputLink(name).lock()) return l.get();
        if (auto l = getInOutputLink(name).lock()) return l.get();
        if (auto l = getInputSignal(name).lock()) return l.get();
        if (auto l = getDataListInput(name).lock()) return l.get();
    } else if (type == std::string("OUTPUT")) {
        if (auto l = getOutputLink(name).lock()) return l.get();
        if (auto l = getInOutputLink(name).lock()) return l.get();
        if (auto l = getOutputSignal(name).lock()) return l.get();
    }

    if (auto l = getInputLink(name).lock()) return l.get();
    if (auto l = getOutputLink(name).lock()) return l.get();
    if (auto l = getInOutputLink(name).lock()) return l.get();
    if (auto l = getInputSignal(name).lock()) return l.get();
    if (auto l = getOutputSignal(name).lock()) return l.get();
    if (auto l = getDataListInput(name).lock()) return l.get();

    return NULL;
}

}
