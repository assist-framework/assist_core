#include <assist/core/model/InternalData.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/links/Params.h>

namespace assist::core {

static std::set<InternalDataContainer*> s_registered_internal_data;

BaseParameter::WPtr ParametricContainer::getParam(const std::string & name) {
    for (auto it=m_setParams.cbegin();it!=m_setParams.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return typename std::weak_ptr<BaseParameter>();
}

void ParametricContainer::ReleaseParamDestroy(BaseParameter* p) {
    //This function does nothing when the shared pointer is deleted (which may happen when the param is moved to another owner)
    //The destruction of the pointer is supposed to be handeled by the component who created it
    //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
    //until the param is registered to the component it is supoosed to be valid
    //most of the time the pointer is a class member of this component
    p->m_owner = NULL;
}

void ParametricContainer::setAttribute(const std::string & name, const std::string & value) {
    for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
        auto data = *it;

        if (data->getName() == name) {
            data->setValueString(value.c_str());
            return;
        }
    }
}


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


void InternalDataContainer::InternalData::loadFromXml(helper::TreeElement::SPtr loadedInternalData) {
    for (auto it=loadedInternalData->attributes().cbegin(); it!=loadedInternalData->attributes().cend(); it++) {
        this->setAttribute(it->first, it->second);
    }
}

void InternalDataContainer::InternalData::saveToXml(helper::TreeElement::SPtr currXmlElem) {
    helper::TreeElement::SPtr internalDataXml = helper::TreeElement::create(this->getClassName());

    for (auto itdp = this->getParams().cbegin(); itdp != this->getParams().cend(); itdp++)
        internalDataXml->setAttribute((*itdp)->getName(), (*itdp)->getValueString());

    currXmlElem->insertEndChild(internalDataXml);
}

void InternalDataContainer::loadFromXml(helper::TreeElement::SPtr elem) {
    setXmlElements(elem);
//    for (auto it=elem->childs().cbegin();it!=elem->childs().cend();it++) {
//        std::cout << "SET XML" << (*it)->Value() << std::endl;
//        setXmlElements((*it));
//    }
}

void InternalDataContainer::saveToXml(helper::TreeElement::SPtr currXmlElem) {
    for (auto itd=m_internalData.cbegin();itd!=m_internalData.cend();itd++) {
        core::InternalDataContainer::InternalData::SPtr d = (*itd).second;
        d->saveToXml(currXmlElem);
    }

    //Save back all the unused XML elements
    for (auto it=getXmlElements()->childs().cbegin();it!=getXmlElements()->childs().cend();it++) {
        core::helper::TreeElement::SPtr e = *it;
        currXmlElem->insertEndChild(e);
    }
}

}
