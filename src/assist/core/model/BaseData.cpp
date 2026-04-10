#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/TaskInputs.h>

namespace assist::core {

bool BaseDataSignal::canConnect(TaskInput_BaseConnectable* c, std::stringstream* err) const {
    if (!can_validate_output_path(c, err)) return false;

    if (c->canConnect(&signal_modification, NULL)) return true;
    if (c->canConnect(&signal_validation, NULL)) return true;
    if (c->canConnect(&signal_invalidation, NULL)) return true;

    if (err) {
        *err << "Connection failed: no compatible signal channel (modification, validation, or invalidation) matched.\n"
             << "Data type: " << core::helper::NameDecoder::decodeFullName(getDataTypeInfo()) << "\n"
             << "Target type: " << core::helper::NameDecoder::decodeFullName(c->getTypeInfo());
    }

    return false;
}

void BaseDataSignal::connect(TaskInput_BaseConnectable * c) {
    if (! canConnect(c)) return;

    validate_output_path(c);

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
