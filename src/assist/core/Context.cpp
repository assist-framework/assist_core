#include <assist/core/Context.h>
#include <assist/core/model/ContextNode.h>

namespace assist::core {

assist::core::Context * s_root = NULL;

assist::core::Context * Context::getRootContext() {
    if (s_root == NULL) s_root = new Context();
    return s_root;
}

void Context::delObject(BaseNode * obj)
{
	if (BaseDataNode* dn = dynamic_cast<BaseDataNode*>(obj)) delData(dn);
	else if (TaskNode * tn = dynamic_cast<TaskNode*>(obj)) delTask(tn);
	else if (ContextNode * cn = dynamic_cast<ContextNode*>(obj)) delContext(cn);
}

BaseNode * Context::findObject(std::string name)
{
	for (auto it=m_data.cbegin();it!=m_data.cend();it++)
	{
		if ((*it)->getName() == name)
		{
			return (*it);
		}
	}
	for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++)
	{
		if ((*it)->getName() == name)
		{
			return (*it);
		}
	}
	for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++)
	{
		if ((*it)->getName() == name)
		{
			return (*it);
		}
	}
	return NULL;
}

ContextNode * Context::createContext(BaseObjectDescription* arg)
{
	ContextNode * obj = new ContextNode();
	std::string value;
	for(auto& param : obj->getParams())
	{
		if(( value = arg->getAttribute(param->getName())).size())
			param->setValueString(value.c_str());
	}
	if (obj) addObject(obj);
	return obj;
}


bool Context::isObjectInLocalContext(BaseNode * obj)
{
	if (BaseDataNode* bd = dynamic_cast<BaseDataNode*>(obj))
	{
		return m_data.find(bd) != m_data.cend();
	}
	else if (TaskNode * tn = dynamic_cast<TaskNode*>(obj))
	{
		return m_tasks.find(tn) != m_tasks.cend();
	}
	else if (ContextNode * cn = dynamic_cast<ContextNode*>(obj))
	{
		return m_contexts.find(cn) != m_contexts.cend();
	}

	return false;
}

bool Context::isObjectInGlobalContext(BaseNode * obj)
{
	if (BaseDataNode* bd = dynamic_cast<BaseDataNode*>(obj))
	{
		return m_data.find(bd) != m_data.cend();
	}
	else if (TaskNode * tn = dynamic_cast<TaskNode*>(obj))
	{
		return m_tasks.find(tn) != m_tasks.cend();
	}
	else if (ContextNode * cn = dynamic_cast<ContextNode*>(obj))
	{
		return m_contexts.find(cn) != m_contexts.cend();
	}

	for(auto context : m_contexts)
	{
		if (context->isObjectInGlobalContext(obj))
			return true;
	}

	return false;
}

void Context::addObject(BaseNode * obj) {
	if (BaseDataNode* bd = dynamic_cast<BaseDataNode*>(obj))
	{
		m_data.insert(bd);
	}
	else if (TaskNode * tn = dynamic_cast<TaskNode*>(obj))
	{
		m_tasks.insert(tn);
	}
	else if (ContextNode * cn = dynamic_cast<ContextNode*>(obj))
	{
		m_contexts.insert(cn);
	}
}

BaseNode * Context::getObject(size_t id)
{
	BaseNode * res;
	if 		((res = getData(id)))	 return res;
	else if ((res = getTask(id))) 	 return res;
	else if ((res = getContext(id))) return res;
	return NULL;
}

ContextNode * Context::getContext(size_t id)
{
	for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++)
	{
		if ((*it)->getId() == id) return *it;
	}
	return NULL;
}

}
