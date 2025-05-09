#include <assist/core/model/Base.h>
#include <assist/core/Context.h>

namespace assist::core {

ConnectableIterator::SPtr BaseLinkContainer::getConnectableIterator() {
    return ConnectableIterator::SPtr(new ConnectableIterator({ConnectableIterator::create_container(m_data_out),
                                                              ConnectableIterator::create_container(m_links_input),
                                                              ConnectableIterator::create_container(m_links_output),
                                                              ConnectableIterator::create_container(m_links_inoutput),
                                                              ConnectableIterator::create_container(m_links_listinput),
                                                              ConnectableIterator::create_container(m_links_signal_in),
                                                              ConnectableIterator::create_container(m_signals)}));
}

void BaseLinkContainer::registerDataOut(BaseDataOut * l) {
    for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterDataOut(l);

    m_data_out.push_back(l->createShared());
    l->setOwner(this);
}

void BaseLinkContainer::registerInputLink(BaseDataLinkIn * l) {
    for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInputLink(l);

    m_links_input.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseLinkContainer::registerOutputLink(BaseDataLinkOut * l) {
    for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterOutputLink(l);

    m_links_output.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseLinkContainer::registerInOutputLink(BaseDataLinkInOut * l) {
    for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInOutputLink(l);

    m_links_inoutput.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseLinkContainer::registerInputSignal(BaseSignalIn * l) {
    for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInputSignal(l);

    m_links_signal_in.push_back(l->createShared());
    l->setLinkOwner(this);
}

void BaseLinkContainer::registerListInput(BaseDataListInput * l) {
    for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterListInput(l);

    m_links_listinput.push_back(l->createShared());
    l->setLinkOwner(this);
}


void BaseLinkContainer::registerOutputSignal(BaseSignalOut * s) {
    for (auto it=m_signals.begin();it!=m_signals.end();it++) {
        if ((*it).get() == s) {
            return;
        }
    }

//        auto it = m_signals.find(&s->getTypeInfo());
//        if (it != m_signals.cend()) {
//            std::cerr << "Warning(error) : signal " << core::helper::NameDecoder::decodeFullName(s->getTypeInfo()) << " already registered " << std::endl;
//        }

    if (s->getOwner()!=NULL)
        s->getOwner()->unregisterOutputSignal(s);


    m_signals.insert(s->createShared());
    s->setOwner(this);
}

void BaseLinkContainer::unregisterDataOut(BaseDataOut * l) {
    for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
        if ((*it).get() == l) {
            unregisterConnectable(l);
            m_data_out.erase(it);
            return;
        }
    }

}

void BaseLinkContainer::unregisterInputLink(BaseDataLinkIn * l) {
    for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
        if ((*it).get() == l) {
            unregisterConnectable(l);
            m_links_input.erase(it);
            return;
        }
    }

}

void BaseLinkContainer::unregisterOutputLink(BaseDataLinkOut * l) {
    for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
        if ((*it).get() == l) {
            unregisterConnectable(l);
            m_links_output.erase(it);
            return;
        }
    }
}

void BaseLinkContainer::unregisterInOutputLink(BaseDataLinkInOut * l) {
    for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
        if ((*it).get() == l) {
            unregisterConnectable(l);
            m_links_inoutput.erase(it);
            return;
        }
    }
}

void BaseLinkContainer::unregisterInputSignal(BaseSignalIn * l) {
    for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
        if ((*it).get() == l) {
            unregisterConnectable(l);
            m_links_signal_in.erase(it);
            return;
        }
    }
}

void BaseLinkContainer::unregisterListInput(BaseDataListInput * l) {
    for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
        if ((*it).get() == l) {
            unregisterConnectable(l);
            m_links_listinput.erase(it);
            return;
        }
    }
}


void BaseLinkContainer::unregisterOutputSignal(BaseSignalOut * s) {
    for (auto it=m_signals.begin();it!=m_signals.end();it++) {
        if ((*it).get() == s) {
            unregisterConnectable(s);
            m_signals.erase(it);
            return;
        }
    }
//        m_signals.erase(&s->getTypeInfo());
}

}
