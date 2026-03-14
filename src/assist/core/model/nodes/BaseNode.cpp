#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {


InputProxy* BaseNodeContext::resolveUpInput(BaseConnectable* start, ContainerContext* target) {
    if (!start || !target) return nullptr;

    ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();
    InputProxy* lastProxy = nullptr;

    while (ctx && ctx != target) {
        auto nodeCtx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!nodeCtx) break;

        lastProxy = nodeCtx->isExportedAsInput(start);

        if (!lastProxy) {
            // On n'exporte pas si le contexte courant est le target (LCA)
            if (ctx == target) break;

            lastProxy = nodeCtx->exportInput(start, "");
            if (!lastProxy) return nullptr; // si export refusé
        }

        ctx = ctx->getParent();
    }

    return lastProxy;
}

OutputProxy* BaseNodeContext::resolveUpOutput(BaseConnectable* start, ContainerContext* target) {
    if (!start || !target) return nullptr;

    ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();
    OutputProxy* lastProxy = nullptr;

    while (ctx && ctx != target) {
        auto nodeCtx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!nodeCtx) break;

        lastProxy = nodeCtx->isExportedAsOutput(start);

        if (!lastProxy) {
            // On n'exporte pas si le contexte courant est le target (LCA)
            if (ctx == target) break;

            lastProxy = nodeCtx->exportOutput(start, "");
            if (!lastProxy) return nullptr; // si export refusé
        }

        ctx = ctx->getParent();
    }

    return lastProxy;
}

void BaseNodeContext::ensureConnectionVisible(BaseConnectable* src, BaseConnectable* dst) {
    if (!src || !dst) return;

    // Contexte des connectables
    auto ctxSrc = src->getConnectableOwner()->getContainerContext();
    auto ctxDst = dst->getConnectableOwner()->getContainerContext();

    if (!ctxSrc || !ctxDst) return;

    // Trouver le Lowest Common Ancestor
    auto lca = ContainerContext::findLCA(ctxSrc, ctxDst);
    if (!lca) return;

    // --- OUTPUT SIDE ---
    ContainerContext* ctx = ctxSrc;
    while (ctx && ctx != lca) {
        auto nodeCtx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!nodeCtx) break;

        auto parentCtx = dynamic_cast<BaseNodeContext*>(ctx->getParent());
        if (!parentCtx) break;

        // On n'exporte pas de pins au niveau du LCA
        BaseNodeContext::resolveUpOutput(src, parentCtx);

        ctx = ctx->getParent();
    }

    // --- INPUT SIDE ---
    ctx = ctxDst;
    while (ctx && ctx != lca) {
        auto nodeCtx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!nodeCtx) break;

        auto parentCtx = dynamic_cast<BaseNodeContext*>(ctx->getParent());
        if (!parentCtx) break;

        // On n'exporte pas de pins au niveau du LCA
        BaseNodeContext::resolveUpInput(dst, parentCtx);

        ctx = ctx->getParent();
    }
}

static void cleanupProxy(InputProxy* p)
{
    auto c = p->getConnectable();

    if (!c->isConnectedThrough(p))
        c->unExportInput(p->getNodeContext());
}

static void cleanupProxy(OutputProxy* p)
{
    auto c = p->getConnectable();

    if (!c->isConnectedThrough(p))
        c->unExportOutput(p->getNodeContext());
}

void BaseNodeContext::addNode(std::shared_ptr<BaseNode> node) {
    if (!node) return;

    ContainerContext* old_ctx = node->m_context;
    auto root = Context::getRootContext();

    struct Connection {
        BaseConnectable* src;
        BaseConnectable* dst;
    };

    //----------------------------------
    // collect connections BEFORE moving node
    //----------------------------------
    std::vector<Connection> connections;

    if (old_ctx) {
        for (auto n : root->getAllNodes()) {
            if (n == node.get())
                continue;

            // Connexions vers le node
            for (auto c : n->getConnectable())
            {
                for (auto c_to : c->connectedTo())
                {
                    if (c_to->getConnectableOwner() == node.get())
                        connections.push_back({c_to, c});
                }
            }

            // Connexions depuis le node
            for (auto c : node->getConnectable())
            {
                for (auto c_to : c->connectedTo())
                {
                    connections.push_back({c, c_to});
                }
            }
        }
    }

    std::cout << "FOUND " << connections.size() << " connections" << std::endl;

    //----------------------------------
    // remove node from old context BEFORE attaching
    //----------------------------------
    if (old_ctx && old_ctx != this)
    {
        auto sptr = old_ctx->getNodeSptr(node.get());
        if (sptr)
        {
            old_ctx->delNode(sptr);
        }
    }

    //----------------------------------
    // attach node to new context
    //----------------------------------
    node->m_context = this;
    m_nodes.push_back(node);

    //----------------------------------
    // ensure visibility for all connections
    //----------------------------------
    for (auto& conn : connections)
    {
        auto srcCtx = conn.src->getConnectableOwner()->getContainerContext();
        auto dstCtx = conn.dst->getConnectableOwner()->getContainerContext();
        auto lca = ContainerContext::findLCA(srcCtx, dstCtx);

        // On ne crée pas de proxy pour le LCA ni le root
        if (!lca || lca == root)
            continue;

        // Export automatique jusqu'au parent du LCA
        BaseNodeContext::resolveUpOutput(conn.src, lca);
        BaseNodeContext::resolveUpInput(conn.dst, lca);
    }

    // //----------------------------------
    // // cleanup proxies safely
    // //----------------------------------
    // std::vector<InputProxy*> inputs;
    // std::vector<OutputProxy*> outputs;

    // for (auto p : inputProxies())
    //     inputs.push_back(p);

    // for (auto p : outputProxies())
    //     outputs.push_back(p);

    // for (auto p : inputs)
    //     cleanupProxy(p);

    // for (auto p : outputs)
    //     cleanupProxy(p);
}

void BaseNodeContext::delNode(std::shared_ptr<BaseNode> node)
{
    m_nodes.erase(
        std::remove(m_nodes.begin(), m_nodes.end(), node),
        m_nodes.end()
    );

    for (auto c : node->getConnectable())
    {
        if (isExportedAsInput(c))
            unExportInput(c);

        if (isExportedAsOutput(c))
            unExportOutput(c);
    }
}

InputProxy* BaseNodeContext::isExportedAsInput(BaseConnectable* c)
{
    for (auto in : m_proxy_input)
    {
        if (in->getConnectable() == c)
            return in.get();
    }
    return nullptr;
}

OutputProxy* BaseNodeContext::isExportedAsOutput(BaseConnectable* c)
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
