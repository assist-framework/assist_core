#include <assist/core/model/InternalData.h>
#include <assist/core/model/BaseData.h>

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

void InternalDataContainer::InternalDataWithParams::loadFromXml(helper::TreeElement::SPtr loadedInternalData) {
    for (auto it=loadedInternalData->attributes().cbegin(); it!=loadedInternalData->attributes().cend(); it++) {
        this->setAttribute(it->first, it->second);
    }
}

void InternalDataContainer::InternalDataWithParams::saveToXml(helper::TreeElement::SPtr currXmlElem) {
    helper::TreeElement::SPtr internalDataXml = helper::TreeElement::create(this->getName());

    for (auto itdp = this->getParams().cbegin(); itdp != this->getParams().cend(); itdp++)
        internalDataXml->setAttribute((*itdp)->getName(), (*itdp)->getValueString());

    currXmlElem->insertEndChild(internalDataXml);
}

}
