#include <assist/core/model/Base.h>
#include <assist/core/Context.h>
#include <cstdarg>

namespace assist::core {

static std::set<InternalDataContainer*> s_registered_internal_data;

InternalDataContainer::InternalDataContainer(InternalDataOwner * o)
: m_owner(o)
, m_loadedXMLElements("none") {
    s_registered_internal_data.insert(this);
}

InternalDataContainer::~InternalDataContainer() {
    s_registered_internal_data.erase(this);
}

const std::set<InternalDataContainer*> & InternalDataContainer::getRegisteredInternalData() {
    return s_registered_internal_data;
}

BaseNode* BaseNode::duplicateToContext(const std::list<std::string>& omit) const
{
    core::BaseObjectDescription currObject;
    currObject.className = getClassName();
    currObject.templateName = getTemplateName();
    for(auto param : getParams())
        if((param->getName()!=std::string("name")) && (std::find(omit.begin(),omit.end(),param->getName()) == omit.end()))
            currObject.setAttribute(param->getName(),param->getValueString());
    return Context::getRootContext()->createObject(&currObject);
}

BaseNode* BaseNode::duplicateToContext() const
{
	std::list<std::string> empty;
	return duplicateToContext(empty);
}

void BaseParameter::setOwner(assist::core::ParametricContainer *owner)
{
	if(owner == NULL)
		return;

    if (m_owner!=NULL) {
        m_owner->unregisterParam(this);
    }

	m_owner = owner;
	m_owner->registerParam(this);
}


}
