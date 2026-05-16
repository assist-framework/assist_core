#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/TaskInputs.h>

namespace assist::core {

bool BaseDataSignal::canConnect(TaskInput_BaseConnectable* c, std::stringstream* err) const {
    if (!can_validate_output_path(c, err)) return false;

    for (auto s : getSignals()) {
        if (c->canConnect(s, NULL)) return true;
    }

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

    for (auto s : getSignals()) {
        c->connect(s);
    }
}

void BaseDataSignal::disconnect(TaskInput_BaseConnectable * c) {
    for (auto s : getSignals()) {
        c->connect(s);
    }
}

}
