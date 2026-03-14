#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/TaskInputs.h>

namespace assist::core {

bool BaseDataSignal::canConnect(TaskInput_BaseConnectable* c) const {
    if (! can_validate_output_path(c)) return false;

    return c->canConnect(&signal_modification) ||
           c->canConnect(&signal_validation) ||
           c->canConnect(&signal_invalidation);
}

void BaseDataSignal::connect(TaskInput_BaseConnectable * c) {
    if (! canConnect(c)) return;
    if (! validate_output_path(c)) return;

    c->connect(&signal_modification);
    c->connect(&signal_validation);
    c->connect(&signal_invalidation);
}

void BaseDataSignal::disconnect(TaskInput_BaseConnectable * c) {
    c->disconnect(&signal_modification);
    c->disconnect(&signal_validation);
    c->disconnect(&signal_invalidation);
}

//void BaseParameter::setOwner(assist::core::ParametricContainer *owner) {
//    if(owner == NULL) return;
//    if(owner == m_owner) return;

//    if (m_owner!=NULL) m_owner->unregisterParam(this);
//    m_owner = owner;
//    m_owner->registerParam(this);

//}

//BaseParameter::~BaseParameter() {
//    if (m_owner) m_owner->unregisterParam(this);
//}

}
