#include <assist/core/Context.h>
#include <assist/core/model/ContextNode.h>

namespace assist::core {

assist::core::Context * s_root = NULL;

assist::core::Context * Context::getRootContext() {
    if (s_root == NULL) s_root = new Context();
    return s_root;
}

void Context::delObject(BaseNode * obj) {
    for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
        if ((*it).get() == obj) {
            delData(*it);
            return;
        }
    }

    for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
        if ((*it).get() == obj) {
            delTask(*it);
            return;
        }
    }

    for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) {
        if ((*it).get() == obj) {
            delContext(*it);
            return;
        }
    }
}

void Context::delObject(BaseNode::SPtr obj) {
    if (BaseDataNode::SPtr dn = dynamic_pointer_cast<BaseDataNode>(obj)) delData(dn);
    else if (TaskNode::SPtr tn = dynamic_pointer_cast<TaskNode>(obj)) delTask(tn);
    else if (ContextNode::SPtr cn = dynamic_pointer_cast<ContextNode>(obj)) delContext(cn);
}

void Context::delContext(ContextNode::WPtr cn) {
    auto c = cn.lock();
    if (!c) return;

    auto it = m_contexts.find(c);
	if (it == m_contexts.cend()) return;
	m_contexts.erase(it);
}

void Context::clear() {
	m_data.clear();
	m_tasks.clear();
    m_contexts.clear();
}

BaseNode::WPtr Context::getLocalObject(std::string name)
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
    return BaseNode::WPtr();
}

BaseNode::WPtr Context::getGlobalObject(std::string name)
{
    BaseNode::WPtr local = getLocalObject(name);
    if(local.lock())
    {
        return local;
    }
    for(auto context : m_contexts)
    {
        local = context->getGlobalObject(name);
        if(local.lock())
            return local;
    }
    return BaseNode::WPtr();
}

BaseNode::WPtr Context::getLocalObject(size_t id)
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
    return BaseNode::WPtr();
}

ContextNode::WPtr Context::getLocalContext(size_t id)
{
    for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) {
        if ((*it)->getId() == id) return *it;
    }
    return ContextNode::WPtr();
}

ContextNode::WPtr Context::getLocalContext(std::string name)
{
    for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) {
        if ((*it)->getName() == name) return *it;
    }
    return ContextNode::WPtr();
}

TaskNode::WPtr Context::getGlobalTask(size_t id)
{
    TaskNode::WPtr local = getLocalTask(id);
    if (local.lock()) {
        return local;
    } else {
        for(auto context : m_contexts)
        {
            local = context->getGlobalTask(id);
            if (local.lock())
                return local;
        }
    }
    return TaskNode::WPtr();
}

TaskNode::WPtr Context::getGlobalTask(std::string name)
{
    TaskNode::WPtr local = getLocalTask(name);
    if (local.lock()) {
        return local;
    } else {
        for(auto context : m_contexts)
        {
            local = context->getGlobalTask(name);
            if (local.lock())
                return local;
        }
    }
    return TaskNode::WPtr();
}

BaseDataNode::WPtr Context::getGlobalData(size_t id)
{
    BaseDataNode::WPtr local =  getLocalData(id);
    if (local.lock()) {
        return local;
    } else {
        for(auto context : m_contexts)
        {
            local = context->getGlobalData(id);
            if (local.lock())
                return local;
        }
    }
    return BaseDataNode::WPtr();
}


BaseDataNode::WPtr Context::getGlobalData(std::string name)
{
    BaseDataNode::WPtr local = getLocalData(name);
    if (local.lock()) {
        return local;
    } else {
        for(auto context : m_contexts) {
            local = context->getGlobalData(name);
            if (local.lock())
                return local;
        }
    }
    return BaseDataNode::WPtr();
}


BaseNode::WPtr Context::getGlobalObject(size_t id)
{
    BaseNode::WPtr local = getLocalObject(id);
    if(local.lock()) {
        return local;
    }

    for(auto context : m_contexts) {
        local = context->getGlobalObject(id);

        if(local.lock())
            return local;
    }

    return BaseNode::WPtr();
}

ContextNode::WPtr Context::getGlobalContext(size_t id) {
    ContextNode::WPtr local = getLocalContext(id);
    if(local.lock()) {
        return local;
    }

    for(auto context : m_contexts) {
        local = context->getGlobalContext(id);

        if(local.lock())
            return local;
    }

    return ContextNode::WPtr();
}


ContextNode::WPtr Context::getGlobalContext(std::string id)
{
    ContextNode::WPtr local = getLocalContext(id);
    if (local.lock()) {
        return local;
    }

    for(auto context : m_contexts) {
        local = context->getGlobalContext(id);

        if(local.lock())
            return local;
    }

    return ContextNode::WPtr();
}


ContextNode::WPtr Context::createContext(BaseObjectDescription* arg)
{
    ContextNode::SPtr obj = ContextNode::SPtr(new ContextNode());
	std::string value;
	for(auto& param : obj->getParams())
	{
		if(( value = arg->getAttribute(param->getName())).size())
			param->setValueString(value.c_str());
	}
    if (obj) m_contexts.insert(obj);
	return obj;
}


}
