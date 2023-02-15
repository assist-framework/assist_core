#include <ros2/flow/model/Base.h>
#include <ros2/flow/Context.h>

namespace ros2::flow {

BaseParameter::InitParams::InitParams(BaseParameter * p, const std::string & name, const std::string & help, ParametricObject * o)
: m_name(name),  m_help(help), m_owner(o) {
    m_owner->registerParam(p);
}

BaseNode* BaseNode::duplicateToContext()
{
	flow::BaseObjectDescription currObject;
	currObject.className = getClassName();
	currObject.templateName = getTemplateName();
	for(auto param : getParams())
		if(param->getName()!=std::string("name"))
			currObject.setAttribute(param->getName(),param->getValueString());
	return Context::getRootContext()->createObject(&currObject);
}

}
