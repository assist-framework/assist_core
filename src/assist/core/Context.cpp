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

void Context::delContext(ContextNode * cn)
{
	auto it = m_contexts.find(cn);
	if (it == m_contexts.cend()) return;
	m_contexts.erase(it);
	delete cn;
}

void Context::clear()
{
	for (auto it=m_data.cbegin();it!=m_data.cend();it++) delete *it;
	for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) delete *it;
	for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) delete *it;
	m_data.clear();
	m_tasks.clear();
	m_contexts.clear();
}

BaseNode * Context::getLocalObject(std::string name)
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

BaseNode * Context::getGlobalObject(std::string name)
{
    BaseNode * local;
    if((local = getLocalObject(name)) != NULL)
    {
        return local;
    }
    for(auto context : m_contexts)
    {
        if((local = context->getGlobalObject(name)) != NULL)
            return local;
    }
    return NULL;
}

BaseNode * Context::getLocalObject(size_t id)
{
	for (auto it=m_data.cbegin();it!=m_data.cend();it++)
	{
		if ((*it)->getId() == id)
		{
			return (*it);
		}
	}
	for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++)
	{
		if ((*it)->getId() == id)
		{
			return (*it);
		}
	}
	for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++)
	{
		if ((*it)->getId() == id)
		{
			return (*it);
		}
	}
	return NULL;
}

ContextNode * Context::getLocalContext(size_t id)
{
    for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) {
        if ((*it)->getId() == id) return *it;
    }
    return NULL;
}

ContextNode * Context::getLocalContext(std::string name)
{
    for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) {
        if ((*it)->getName() == name) return *it;
    }
    return NULL;
}

TaskNode * Context::getGlobalTask(size_t id)
{
    TaskNode * local = NULL;
    if ((local = getLocalTask(id)))
    {
        return local;
    }
    else
    {
        for(auto context : m_contexts)
        {
            if ((local = context->getGlobalTask(id)))
                return local;
        }
    }
    return NULL;
}

TaskNode * Context::getGlobalTask(std::string name)
{
    TaskNode * local = NULL;
    if ((local = getLocalTask(name)))
    {
        return local;
    }
    else
    {
        for(auto context : m_contexts)
        {
            if ((local = context->getGlobalTask(name)))
                return local;
        }
    }
    return NULL;
}

BaseDataNode * Context::getGlobalData(size_t id)
{
    BaseDataNode * local = NULL;
    if ((local = getLocalData(id)))
    {
        return local;
    }
    else
    {
        for(auto context : m_contexts)
        {
            if ((local = context->getGlobalData(id)))
                return local;
        }
    }
    return NULL;
}


BaseDataNode * Context::getGlobalData(std::string name)
{
    BaseDataNode * local = NULL;
    if ((local = getLocalData(name)))
    {
        return local;
    }
    else
    {
        for(auto context : m_contexts)
        {
            if ((local = context->getGlobalData(name)))
                return local;
        }
    }
    return NULL;
}


BaseNode * Context::getGlobalObject(size_t id)
{
    BaseNode * local;
    if((local = getLocalObject(id)) != NULL)
    {
        return local;
    }
    for(auto context : m_contexts)
    {
        if((local = context->getGlobalObject(id)) != NULL)
            return local;
    }
    return NULL;
}

ContextNode * Context::getGlobalContext(size_t id)
{
    ContextNode * local;
    if((local = getLocalContext(id)) != NULL)
    {
        return local;
    }
    for(auto context : m_contexts)
    {
        if((local = context->getGlobalContext(id)) != NULL)
            return local;
    }
    return NULL;
}


ContextNode * Context::getGlobalContext(std::string id)
{
    ContextNode * local;
    if((local = getLocalContext(id)) != NULL)
    {
        return local;
    }
    for(auto context : m_contexts)
    {
        if((local = context->getGlobalContext(id)) != NULL)
            return local;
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

}
