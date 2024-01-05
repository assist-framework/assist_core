#include <assist/core/model/Base.h>
#include <assist/core/Context.h>

namespace assist::core {

void BaseParameter::setOwner(assist::core::ParametricContainer *owner) {
	if(owner == NULL)
		return;

    if (m_owner!=NULL) {
        m_owner->unregisterParam(this);
    }

	m_owner = owner;
	m_owner->registerParam(this);
}

BaseParameter::~BaseParameter() {
    if (m_owner)
        m_owner->unregisterParam(this);
}

}
