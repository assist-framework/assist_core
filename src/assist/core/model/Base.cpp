#include <assist/core/model/Base.h>
#include <assist/core/Context.h>

namespace assist::core {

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
