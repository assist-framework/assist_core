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

void TaskNode::load_object(core::helper::TreeElement::SPtr node) {
    for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
        if (it->first == "classname") continue;
        else if (it->first == "template") continue;
        else if (it->first == "id") continue;
        else setAttribute(it->first,it->second);
    }
}

void TaskNode::save_object(core::helper::TreeElement::SPtr node) {
    helper::TreeElement::SPtr component = helper::TreeElement::create(getClassName());

    if (! getTemplateName().empty()) {
        component->setAttribute("template", getTemplateName());
    }

    if (! getNamespaceName().empty()) {
        component->setAttribute("namespace", getNamespaceName());
    }

    component->setAttribute("id",getId());

    for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
        (*itd)->save(component);
        (*itd)->save_connection(component);
//        component->setAttribute(d->getName(), d->getValueString());
    }

    //Do input links
    for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do output links
    for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do output links
    for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do signalIn links
    for (auto itd=getInputSignals().cbegin();itd!=getInputSignals().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do signalOut links
    for (auto itd=getOutputSignals().cbegin();itd!=getOutputSignals().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do datalist links
    for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    node->insertEndChild(component);
}

BaseConnectable * TaskNode::getConnectable(const std::string & name, const std::string & type) {
    if (type == std::string("INPUT")) {
        if (auto l = getInputLink(name).lock()) return l.get();
        if (auto l = getInOutputLink(name).lock()) return l.get();
        if (auto l = getInputSignal(name).lock()) return l.get();
        if (auto l = getDataListInput(name).lock()) return l.get();
        if (auto l = getParam(name).lock()) return l.get();
    } else if (type == std::string("OUTPUT")) {
        if (auto l = getOutputLink(name).lock()) return l.get();
        if (auto l = getInOutputLink(name).lock()) return l.get();
        if (auto l = getOutputSignal(name).lock()) return l.get();
        if (auto l = getParam(name).lock()) return l.get();
    }

    if (auto l = getParam(name).lock()) return l.get();
    if (auto l = getInputLink(name).lock()) return l.get();
    if (auto l = getOutputLink(name).lock()) return l.get();
    if (auto l = getInOutputLink(name).lock()) return l.get();
    if (auto l = getInputSignal(name).lock()) return l.get();
    if (auto l = getOutputSignal(name).lock()) return l.get();
    if (auto l = getDataListInput(name).lock()) return l.get();

    return NULL;
}

}
