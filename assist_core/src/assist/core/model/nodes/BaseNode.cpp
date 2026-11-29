#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {

bool BaseNode::isComponentOwned() const {
    if (!m_context) return false;
    for (auto* node : m_context->getStaticNodes())
        if (node == this) return true;
    return false;
}

void BaseNode::setContainerContext(ContainerContext* newContext) {
    if (newContext) {
        newContext->moveNode(this);
        return;
    } else {
        if (m_context) m_context->delNodeSPtr(getNodeSptr()); // call delete (task cannot be called)
    }
}

const char* BaseNode::getDescription() const
{
    return ObjectFactoryBase::getObjectDescription(this);
}

bool BaseNode::NodeNameParam::update(const std::string& name)
{
    if (name == m_name)
        return true;

    if (name.empty())
    {
        std::cerr << "[Node] A component name cannot be empty." << std::endl;
        return false;
    }

    if (name.find("/") != std::string::npos ||
        name.find("@") != std::string::npos ||
        name.find("~") != std::string::npos ||
        name.find(".") != std::string::npos ||
        name.find("#") != std::string::npos)
    {
        std::cerr << "[Node] Invalid component name '" << name
                  << "': '/', '@', '~', '.', and '#' are reserved characters." << std::endl;
        return false;
    }

    if (m_node->m_context)
        m_name = m_node->m_context->makeUniqueName(name);
    else
        m_name = name;

    return true;
}

}
