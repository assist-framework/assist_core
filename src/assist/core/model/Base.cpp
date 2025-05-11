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
                                                              ConnectableIterator::create_container(m_signals_out)}));
}


void BaseSignalHandler::unregisterOutputSignal(BaseSignalOut * s) {
    for (auto it=m_signals_out.begin();it!=m_signals_out.end();it++) {
        if ((*it).get() == s) {
            m_signals_out.erase(it);
            return;
        }
    }
}

void BaseSignalHandler::registerOutputSignal(std::shared_ptr<BaseSignalOut> l) {
    for (auto it=m_signals_out.cbegin();it!=m_signals_out.cend();it++) {
        if ((*it).get() == l.get()) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterOutputSignal(l.get());

    m_signals_out.insert(l);
    l->setOwner(this);
}

void BaseLinkContainer::registerDataOut(std::shared_ptr<BaseDataOut> l) {
    for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
        if ((*it).get() == l.get()) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterDataOut(l.get());

    m_data_out.push_back(l);
    l->setOwner(this);
}

void BaseLinkContainer::registerInputLink(std::shared_ptr<BaseDataLinkIn> l) {
    for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
        if ((*it).get() == l.get()) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInputLink(l.get());

    m_links_input.push_back(l);
    l->setLinkOwner(this);
}

void BaseLinkContainer::registerOutputLink(std::shared_ptr<BaseDataLinkOut> l) {
    for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
        if ((*it).get() == l.get()) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterOutputLink(l.get());

    m_links_output.push_back(l);
    l->setLinkOwner(this);
}

void BaseLinkContainer::registerInOutputLink(std::shared_ptr<BaseDataLinkInOut> l) {
    for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
        if ((*it).get() == l.get()) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInOutputLink(l.get());

    m_links_inoutput.push_back(l);
    l->setLinkOwner(this);
}

void BaseLinkContainer::registerInputSignal(std::shared_ptr<BaseSignalIn> l) {
    for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
        if ((*it).get() == l.get()) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterInputSignal(l.get());

    m_links_signal_in.push_back(l);
    l->setLinkOwner(this);
}

void BaseLinkContainer::registerListInput(std::shared_ptr<BaseDataListInput> l) {
    for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
        if ((*it).get() == l.get()) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterListInput(l.get());

    m_links_listinput.push_back(l);
    l->setLinkOwner(this);
}


void BaseLinkContainer::registerOutputSignal(std::shared_ptr<BaseSignalOut> s) {
    for (auto it=m_signals_out.begin();it!=m_signals_out.end();it++) {
        if ((*it).get() == s.get()) {
            return;
        }
    }

//        auto it = m_signals.find(&s->getTypeInfo());
//        if (it != m_signals.cend()) {
//            std::cerr << "Warning(error) : signal " << core::helper::NameDecoder::decodeFullName(s->getTypeInfo()) << " already registered " << std::endl;
//        }

    if (s->getOwner()!=NULL)
        s->getOwner()->unregisterOutputSignal(s.get());


    m_signals_out.insert(s);
    s->setOwner(this);
}

void BaseLinkContainer::unregisterDataOut(BaseDataOut * l) {
    for (auto it=m_data_out.cbegin();it!=m_data_out.cend();it++) {
        if ((*it).get() == l) {
            m_data_out.erase(it);
            return;
        }
    }

}

void BaseLinkContainer::unregisterInputLink(BaseDataLinkIn * l) {
    for (auto it=m_links_input.cbegin();it!=m_links_input.cend();it++) {
        if ((*it).get() == l) {
            m_links_input.erase(it);
            return;
        }
    }

}

void BaseLinkContainer::unregisterOutputLink(BaseDataLinkOut * l) {
    for (auto it=m_links_output.cbegin();it!=m_links_output.cend();it++) {
        if ((*it).get() == l) {
            m_links_output.erase(it);
            return;
        }
    }
}

void BaseLinkContainer::unregisterInOutputLink(BaseDataLinkInOut * l) {
    for (auto it=m_links_inoutput.cbegin();it!=m_links_inoutput.cend();it++) {
        if ((*it).get() == l) {
            m_links_inoutput.erase(it);
            return;
        }
    }
}

void BaseLinkContainer::unregisterInputSignal(BaseSignalIn * l) {
    for (auto it=m_links_signal_in.cbegin();it!=m_links_signal_in.cend();it++) {
        if ((*it).get() == l) {
            m_links_signal_in.erase(it);
            return;
        }
    }
}

void BaseLinkContainer::unregisterListInput(BaseDataListInput * l) {
    for (auto it=m_links_listinput.cbegin();it!=m_links_listinput.cend();it++) {
        if ((*it).get() == l) {
            m_links_listinput.erase(it);
            return;
        }
    }
}


void BaseLinkContainer::unregisterOutputSignal(BaseSignalOut * s) {
    for (auto it=m_signals_out.begin();it!=m_signals_out.end();it++) {
        if ((*it).get() == s) {
            m_signals_out.erase(it);
            return;
        }
    }
//        m_signals.erase(&s->getTypeInfo());
}

}
