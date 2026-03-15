#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {


void BaseNodeContext::unExportInputFrom(BaseConnectable * c, BaseNodeContext * target) {
    if (!c) return;

    if (this == target) return;
    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) return;
    if (isExportedAsInput(c)) local_unExportInput(c);
    parent->unExportInputFrom(c, target);
}

void BaseNodeContext::unExportOutputFrom(BaseConnectable * c, BaseNodeContext * target) {
    if (!c) return;

    if (this == target) return;
    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) return;
    if (isExportedAsOutput(c)) local_unExportOutput(c);

    parent->unExportOutputFrom(c, target);
}

bool BaseNodeContext::canUnExportInputFrom(const BaseConnectable * c, BaseNodeContext * target) {
    if (!c) return false;

    if (!canDynamicExport()) return false;
    if (this == target) return true;
    if (!isExportedAsInput(c)) return false;

     auto parent = dynamic_cast<BaseNodeContext*>(getParent());
     if (!parent) return false;

     return parent->canUnExportInputFrom(c, target);
}

bool BaseNodeContext::canUnExportOutputFrom(const BaseConnectable * c, BaseNodeContext * target) {
    if (!c) return false;

    if (!canDynamicExport()) return false;

    if (this == target) return true;

    if (!isExportedAsOutput(c))        return false;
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

InputProxy * BaseNodeContext::exportInputFrom(BaseConnectable * c, BaseNodeContext * target, const std::string & name) {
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

OutputProxy * BaseNodeContext::exportOutputFrom(BaseConnectable * c,BaseNodeContext * target,const std::string & name) {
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

InputProxy * BaseNodeContext::local_exportInput(BaseConnectable * c, std::string name) {
    if(auto * i = isExportedAsInput(c)) return i;

    std::shared_ptr<InputProxy> res;

    if(name.empty()) res = std::make_shared<InputProxy>(c,this);
    else res = std::make_shared<InputProxy>(c, this, name);

    m_proxy_input.insert(res);
    return res.get();
}

OutputProxy * BaseNodeContext::local_exportOutput(BaseConnectable * c, std::string name) {
    if(auto * o = isExportedAsOutput(c)) return o;

    std::shared_ptr<OutputProxy> res;

    if(name.empty()) res = std::make_shared<OutputProxy>(c, this);
    else res = std::make_shared<OutputProxy>(c, this, name);

    m_proxy_output.insert(res);
    return res.get();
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

void BaseNodeContext::addNode(std::shared_ptr<BaseNode> node) {
    if (!node) return;

    ContainerContext* old_ctx = node->m_context;
    auto root = Context::getRootContext();

    struct Connection {
        BaseConnectable* a;
        BaseConnectable* b;
    };

    //----------------------------------
    // 1) collect connections BEFORE moving node
    //----------------------------------
    std::vector<Connection> connections;
    if (old_ctx) {
        for (auto n : root->getAllNodes()) {
            if (n == node.get()) continue;

            for (auto c1 : node->getConnectable()) {
                for (auto c2 : n->getConnectable()) {
                    if (c1->isConnectedTo(c2)) connections.push_back({c1, c2});
                    else if (c2->isConnectedTo(c1)) connections.push_back({c1, c2});
                }
            }
        }
    }

    std::cout << "FOUND " << connections.size() << " connections" << std::endl;

    //----------------------------------
    // 2) check if node can be moved
    //----------------------------------
    node->m_context = this; // temp affect the context to check if pin can be exported !
    for (const Connection & conn : connections) {
        bool valid = conn.a->can_validate_input_path(conn.b) ||
                     conn.a->can_validate_output_path(conn.b) ||
                     conn.b->can_validate_input_path(conn.a) ||
                     conn.b->can_validate_output_path(conn.b);

        if (! valid) {
            node->m_context = old_ctx; // temp affect the context to check if pin can be exported !
            std::cerr << "Cannot move node, proxy export blocked" << std::endl;
            return;
        }
    }
    node->m_context = old_ctx; // temp affect the context to check if pin can be exported !

    //----------------------------------
    // 3) remove node from old context (cleanup proxies)
    //----------------------------------
    if (old_ctx && old_ctx != this) {
        auto sptr = old_ctx->getNodeSptr(node.get());
        if (sptr) old_ctx->delNode(sptr);
    }

    //----------------------------------
    // 4) attach node to new context
    //----------------------------------
    node->m_context = this;
    m_nodes.push_back(node);

    //----------------------------------
    // 5) export proxies for all connections
    //----------------------------------
    for (auto& conn : connections) {
        if (conn.a->can_validate_input_path(conn.b)) conn.a->validate_input_path(conn.b);
        else if (conn.a->can_validate_output_path(conn.b)) conn.a->validate_output_path(conn.b);
        else if (conn.b->can_validate_input_path(conn.a)) conn.b->validate_input_path(conn.a);
        else if (conn.b->can_validate_output_path(conn.b)) conn.b->validate_output_path(conn.b);
    }
}

void BaseNodeContext::delNode(std::shared_ptr<BaseNode> node)
{
    m_nodes.erase(
        std::remove(m_nodes.begin(), m_nodes.end(), node),
        m_nodes.end()
    );

    for (auto c : node->getConnectable())
    {
        c->unExportInput(dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext()));
        c->unExportOutput(dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext()));
    }
}

InputProxy* BaseNodeContext::isExportedAsInput(const BaseConnectable* c)
{
    for (auto in : m_proxy_input)
    {
        if (in->getConnectable() == c)
            return in.get();
    }
    return nullptr;
}

OutputProxy* BaseNodeContext::isExportedAsOutput(const BaseConnectable *c)
{
    for (auto out : m_proxy_output)
    {
        if (out->getConnectable() == c)
            return out.get();
    }
    return nullptr;
}

void BaseNode::setContainerContext(ContainerContext* newContext) {
    if (m_context == newContext) return;
    if (!newContext) return;

    auto sptr = m_context ? m_context->getNodeSptr(this) : std::shared_ptr<BaseNode>(this);
    newContext->addNode(sptr);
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
