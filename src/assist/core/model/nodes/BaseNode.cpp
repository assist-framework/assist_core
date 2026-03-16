#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {

void BaseNodeContext::unExportInput(BaseConnectable * c) {
    local_unExportInput(c);

    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (parent) parent->unExportInput(c);
}

void BaseNodeContext::unExportOutput(BaseConnectable * c) {
    local_unExportOutput(c);

    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (parent) parent->unExportOutput(c);
}

bool BaseNodeContext::canUnExportInputFrom(const BaseConnectable * c, BaseNodeContext * target) {
    if (!c) return false;

    if (!canDynamicExport()) return false;
    if (this == target) return true;
    if (!findExportedAsInput(c)) return false;

     auto parent = dynamic_cast<BaseNodeContext*>(getParent());
     if (!parent) return false;

     return parent->canUnExportInputFrom(c, target);
}

bool BaseNodeContext::canUnExportOutputFrom(const BaseConnectable * c, BaseNodeContext * target) {
    if (!c) return false;

    if (!canDynamicExport()) return false;

    if (this == target) return true;

    if (!findExportedAsOutput(c)) return false;
    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) return false;

    return parent->canUnExportOutputFrom(c, target);
}

bool BaseNodeContext::canExportInputFrom(const BaseConnectable * c, BaseNodeContext * target) {
    if (! canDynamicExport()) return false;

    if (this == target) return true;

    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) return false;

    return parent->canExportInputFrom(c, target);
}

bool BaseNodeContext::exportInputFrom(BaseConnectable * c, BaseNodeContext * target, const std::string & name) {
    core::ContainerContext * ctx = this;
    while (ctx != NULL) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (! node_ctx) return NULL;

        if (node_ctx == target) return node_ctx->local_exportInput(c,name);
        else node_ctx->local_exportInput(c,name);

        ctx = ctx->getParent();
    }
    return NULL;
}

bool BaseNodeContext::canExportOutputFrom(const BaseConnectable *c, BaseNodeContext * target) {
    if (! canDynamicExport()) return false;

    if (this == target) return true;
    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) return false;

    return parent->canExportOutputFrom(c, target);
}

bool BaseNodeContext::exportOutputFrom(BaseConnectable * c,BaseNodeContext * target,const std::string & name) {
    core::ContainerContext * ctx = this;
    while (ctx != NULL) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (! node_ctx) return NULL;

        if (node_ctx == target) return node_ctx->local_exportOutput(c,name);
        else node_ctx->local_exportOutput(c,name);

        ctx = ctx->getParent();
    }
    return NULL;
}

bool BaseNodeContext::local_exportInput(BaseConnectable * c, std::string name) {
    if (! canDynamicExport()) return false;
    if (findExportedAsInput(c)) return true;

    std::shared_ptr<InputProxy> res;
    if(name.empty()) res = std::make_shared<InputProxy>(c,this, makeUniqueProxyName(c->getName()));
    else res = std::make_shared<InputProxy>(c, this, makeUniqueProxyName(name));

    m_proxy_input.insert(res);
    return true;
}

bool BaseNodeContext::local_exportOutput(BaseConnectable * c, std::string name) {
    if (! canDynamicExport()) return false;
    if (findExportedAsOutput(c)) return true;

    std::shared_ptr<OutputProxy> res;

    if(name.empty()) res = std::make_shared<OutputProxy>(c, this, makeUniqueProxyName(c->getName()));
    else res = std::make_shared<OutputProxy>(c, this, makeUniqueProxyName(name));

    m_proxy_output.insert(res);
    return false;
}

bool BaseNodeContext::proxyNameExists(const std::string & id) const {
    for (auto it=m_proxy_input.cbegin();it!=m_proxy_input.cend();it++) {
        if ((*it)->getName() == id) return true;
    }

    for (auto it=m_proxy_output.cbegin();it!=m_proxy_output.cend();it++) {
        if ((*it)->getName() == id) return true;
    }

    return false;
}


void BaseNodeContext::local_unExportInput(BaseConnectable * in) {
    auto pos = std::find_if(
        m_proxy_input.begin(),
        m_proxy_input.end(),
        [in](const std::shared_ptr<InputProxy>& p) {
            return p->getConnectable() == in;
        });

    if (pos != m_proxy_input.end()) m_proxy_input.erase(pos);
}

void BaseNodeContext::local_unExportOutput(BaseConnectable * out) {
    auto pos = std::find_if(
        m_proxy_output.begin(),
        m_proxy_output.end(),
        [out](const std::shared_ptr<OutputProxy>& p) {
            return p->getConnectable() == out;
        });

    if (pos != m_proxy_output.end()) m_proxy_output.erase(pos);
}

void BaseNodeContext::storeNodeSPtr(std::shared_ptr<BaseNode> node) {
    if (!node) return;

    node->d_name.beginEdit().update(makeUniqueName(node->getClassName()));
    node->d_name.endEdit();

    m_nodes.push_back(node);
}

void BaseNodeContext::delNodeSPtr(std::shared_ptr<BaseNode> node) {
    m_nodes.erase(
        std::remove(m_nodes.begin(), m_nodes.end(), node),
        m_nodes.end()
    );
}

InputProxy* BaseNodeContext::findExportedAsInput(const BaseConnectable* c)
{
    for (auto in : m_proxy_input)
    {
        if (in->getConnectable() == c)
            return in.get();
    }
    return nullptr;
}

OutputProxy* BaseNodeContext::findExportedAsOutput(const BaseConnectable *c)
{
    for (auto out : m_proxy_output)
    {
        if (out->getConnectable() == c)
            return out.get();
    }
    return nullptr;
}

void BaseNode::setContainerContext(ContainerContext* newContext) {
    if (newContext) {
        if (m_context) newContext->moveNode(m_context->getNodeSptr(this));
        else newContext->moveNode(std::shared_ptr<BaseNode>(this));
    } else {
        if (m_context) m_context->delNodeSPtr(m_context->getNodeSptr(this));
    }
}

std::weak_ptr<BaseNode> BaseNode::getWptr()
{
    if (!m_context)
        return std::weak_ptr<BaseNode>();

    return m_context->getNodeSptr(this);
}

const char* BaseNode::getDescription() const
{
    return ObjectFactory::getObjectDescription(this);
}

bool BaseNode::NodeNameParam::update(const std::string& name)
{
    if (name == m_name)
        return true;

    if (name.empty())
    {
        std::cerr << "Cannot set empty name" << std::endl;
        return false;
    }

    if (name.find("/") != std::string::npos ||
        name.find("@") != std::string::npos ||
        name.find("~") != std::string::npos ||
        name.find(".") != std::string::npos ||
        name.find("#") != std::string::npos)
    {
        std::cerr << "Invalid character in node name" << std::endl;
        return false;
    }

    if (m_node->m_context)
        m_name = m_node->m_context->makeUniqueName(name);
    else
        m_name = name;

    return true;
}

}
