#include <assist/core/model/links/Signals.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/Context.h>

namespace assist::core {



bool BaseSignalIn::canAddInput(BaseConnectable * l) {
    if (l == NULL) return false;

    if (getTypeInfo() == typeid(TaskEvent_Any)) {
        return dynamic_cast<core::BaseSignalOut*>(l) != NULL ||
               dynamic_cast<core::BaseDataSignal*>(l) != NULL;
    } else if (auto s = dynamic_cast<core::BaseDataSignal*>(l)) {
        // if (getTypeInfo() == typeid(TaskEvent_Modification)) return true;
        // if (getTypeInfo() == typeid(TaskEvent_DataValidation)) return true;
        // if (getTypeInfo() == typeid(TaskEvent_DataInvalidation)) return true;
        for (auto it=s->getSignals().cbegin();it!=s->getSignals().cend();it++) {
            if (getTypeInfo() == (*it)->getType()) return true;
        }

        return false;
    } else if (auto s = dynamic_cast<core::BaseSignalOut*>(l)) {
        return s->getTypeInfo() == l->getTypeInfo();
    }

    return false;
}

void BaseSignalIn::addInput(BaseConnectable * l) {
    if (l==NULL) return;
    if (hasInput(l)) return;

    if (canAddInput(l)) {
        m_connectedLinks.push_back(l);
        l->addOutput(this);
        doAddInput(l);
        signal_connection.notify(this,l);
    }
}

void BaseSignalIn::delInput(BaseConnectable * l) {
    if(!l) return;

    for (unsigned i=0;i<m_connectedLinks.size();i++) {
        if (m_connectedLinks[i] == l) {
            m_connectedLinks.erase(m_connectedLinks.begin()+i);

            l->delOutput(this);
            doDelInput(l);

            signal_disconnection.notify(this,l);
            return;
        }
    }
}

}

