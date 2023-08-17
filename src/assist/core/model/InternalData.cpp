#include <assist/core/model/InternalData.h>

namespace assist::core {

static std::set<InternalDataContainer*> s_registered_internal_data;

InternalDataContainer::InternalDataContainer(InternalDataOwner * o)
: m_owner(o)
, m_loadedXMLElements(helper::TreeElement::create("none")) {
    s_registered_internal_data.insert(this);
}

InternalDataContainer::~InternalDataContainer() {
    s_registered_internal_data.erase(this);
}

const std::set<InternalDataContainer*> & InternalDataContainer::getRegisteredInternalData() {
    return s_registered_internal_data;
}

}
