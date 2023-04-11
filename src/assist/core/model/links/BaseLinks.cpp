#include <assist/core/model/Base.h>
#include <assist/core/model/links/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core {

void BaseLink::InitLink::registerInputLink(BaseDataLinkIn * l) const {
    m_owner->registerInputLink(l);
}

void BaseLink::InitLink::registerOutputLink(BaseDataLinkOut * l) const {
    m_owner->registerOutputLink(l);
}

void BaseLink::InitLink::registerInOutputLink(BaseDataLinkInOut * l) const {
    m_owner->registerInOutputLink(l);
}

void BaseLink::InitLink::registerSignalIn(SignalIn * l) const {
    m_owner->registerSignalIn(l);
}

void BaseLink::InitLink::registerSignalOut(SignalOut * l) const {
    m_owner->registerSignalOut(l);
}


}
