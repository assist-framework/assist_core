#include <assist/core/model/Base.h>
#include <assist/core/Context.h>

namespace assist::core {

void BaseConnectable::doAddInput(BaseConnectable*c) {
    if (m_inputs.find(c) != m_inputs.cend()) return;

    m_inputs.insert(c);
    // c->m_outputs.insert(this);
    c->doAddOutput(this);

    signal_connection.notify_event(this,c);
}

void BaseConnectable::doAddOutput(BaseConnectable*c) {
    if (m_outputs.find(c) != m_outputs.cend()) return;

    m_outputs.insert(c);
    // c->m_inputs.insert(this);
    c->doAddInput(this);

    signal_connection.notify_event(this,c);
}

void BaseConnectable::doDelInput(BaseConnectable*c) {
    if (m_inputs.find(c) == m_inputs.cend()) return;

    m_inputs.erase(c);
    // c->m_outputs.erase(this);
    c->doDelOutput(this);

    signal_disconnection.notify_event(this,c);
}

void BaseConnectable::doDelOutput(BaseConnectable*c) {
    if (m_outputs.find(c) == m_outputs.cend()) return;

    m_outputs.erase(c);
    // c->m_inputs.erase(this);
    c->doDelInput(this);

    signal_disconnection.notify_event(this,c);
}


ConnectableIterator::SPtr BaseLinkContainer::getConnectableIterator() {
    return ConnectableIterator::SPtr(new ConnectableIterator({ConnectableIterator::create_container(m_data_out),
                                                              ConnectableIterator::create_container(m_links_input),
                                                              ConnectableIterator::create_container(m_links_output),
                                                              ConnectableIterator::create_container(m_links_inoutput),
                                                              ConnectableIterator::create_container(m_links_listinput),
                                                              // ConnectableIterator::create_container(m_links_signal_in),
                                                              ConnectableIterator::create_container(m_signals_out)}));
}

}
