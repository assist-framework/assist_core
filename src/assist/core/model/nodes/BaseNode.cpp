#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>

namespace assist::core {

static unsigned s_nb_created_nodes = 0;

BaseNode::BaseNode()
: InternalDataOwner()
, sout(this)
, serr(this)
, sendl(this)
, d_name(initParams(&d_name, "name", "Name of the component"))
, d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
, m_internalData(this)
, m_id((size_t) this)
, m_group_id(0)
{
    s_nb_created_nodes++;
}

std::weak_ptr<BaseDataLinkIn> BaseNode::getInputLink(const std::string & name) {
    return getObjectFromName(name,m_links_input);
}

std::weak_ptr<BaseDataLinkOut> BaseNode::getOutputLink(const std::string & name) {
    return getObjectFromName(name,m_links_output);
}

std::weak_ptr<BaseDataLinkInOut> BaseNode::getInOutputLink(const std::string & name) {
    return getObjectFromName(name,m_links_inoutput);
}

std::weak_ptr<BaseSignalIn> BaseNode::getInputSignal(const std::string & name) {
    return getObjectFromName(name,m_links_signal_in);
}

std::weak_ptr<BaseDataListInput> BaseNode::getDataListInput(const std::string & name) {
    return getObjectFromName(name,m_links_listinput);
}

void BaseNode::registerParameter(BaseParameter * l) {
    for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterParameter(l);

    m_params.push_back(l->createShared());
    l->setOwner(this);
}

void BaseNode::registerDataOut(BaseDataOut * l) {
    for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterDataOut(l);

    m_data_out.push_back(l->createShared());
    l->setOwner(this);
}

void BaseNode::registerInputLink(BaseDataLinkIn * l) {
    for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInputLink(l);

    m_links_input.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseNode::registerOutputLink(BaseDataLinkOut * l) {
    for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterOutputLink(l);

    m_links_output.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseNode::registerInOutputLink(BaseDataLinkInOut * l) {
    for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInOutputLink(l);

    m_links_inoutput.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseNode::registerInputSignal(BaseSignalIn * l) {
    for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInputSignal(l);

    m_links_signal_in.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseNode::registerListInput(BaseDataListInput * l) {
    for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterListInput(l);

    m_links_listinput.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseNode::unregisterParameter(BaseParameter * l) {
    for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
        if ((*it).get() == l) {
            m_params.erase(it);
            return;
        }
    }

}

void BaseNode::unregisterDataOut(BaseDataOut * l) {
    for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
        if ((*it).get() == l) {
            m_data_out.erase(it);
            return;
        }
    }

}

void BaseNode::unregisterInputLink(BaseDataLinkIn * l) {
    for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
        if ((*it).get() == l) {
            m_links_input.erase(it);
            return;
        }
    }

}

void BaseNode::unregisterOutputLink(BaseDataLinkOut * l) {
    for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
        if ((*it).get() == l) {
            m_links_output.erase(it);
            return;
        }
    }
}

void BaseNode::unregisterInOutputLink(BaseDataLinkInOut * l) {
    for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
        if ((*it).get() == l) {
            m_links_inoutput.erase(it);
            return;
        }
    }
}

void BaseNode::unregisterInputSignal(BaseSignalIn * l) {
    for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
        if ((*it).get() == l) {
            m_links_signal_in.erase(it);
            return;
        }
    }
}

void BaseNode::unregisterListInput(BaseDataListInput * l) {
    for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
        if ((*it).get() == l) {
            m_links_listinput.erase(it);
            return;
        }
    }
}


unsigned BaseNode::getNbCreatedNodes() { return s_nb_created_nodes; }

}
