#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {

struct Connection {
    BaseConnectable* src;
    BaseConnectable* dst;
};

InputProxy* BaseNodeContext::resolveUpInput(BaseConnectable* start, ContainerContext* target) {
    if (!start || !target) return nullptr;

    ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();
    InputProxy* current = nullptr;

    while (ctx && ctx != target) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!node_ctx) break;

        current = node_ctx->isExportedAsInput(start);
        if (!current) {
            // appeler exportInput pour créer le proxy automatiquement
            current = node_ctx->exportInput(start, "");
            if (!current) return nullptr; // si le contexte refuse l'export, on stop
        }

        ctx = ctx->getParent();
    }

    return current;
}

OutputProxy* BaseNodeContext::resolveUpOutput(BaseConnectable* start, ContainerContext* target) {
    if (!start || !target) return nullptr;

    ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();
    OutputProxy* current = nullptr;

    while (ctx && ctx != target) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!node_ctx) break;

        current = node_ctx->isExportedAsOutput(start);
        if (!current) {
            // appeler exportOutput pour créer le proxy automatiquement
            current = node_ctx->exportOutput(start, "");
            if (!current) return nullptr; // si refus, on stop
        }

        ctx = ctx->getParent();
    }

    return current;
}

// InputProxy* BaseNodeContext::resolveUpInput(BaseConnectable* start,ContainerContext* target) {
//     if (!start || !target) return nullptr;

//     ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();

//     InputProxy * current = nullptr;
//     while (ctx && ctx != target) {
//         if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(ctx)) {
//             current = node_ctx->isExportedAsInput(start);
//             if (!current) return nullptr;
//             ctx = ctx->getParent();
//         } else {// autorisé au root
//             return current;
//         }
//     }

//     return current;
// }

// OutputProxy* BaseNodeContext::resolveUpOutput(BaseConnectable* start,ContainerContext* target) {
//     if (!start || !target) return nullptr;

//     ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();

//     OutputProxy * current = nullptr;
//     while (ctx && ctx != target) {
//         if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(ctx)) {
//             current = node_ctx->isExportedAsOutput(start);
//             if (!current) return nullptr;
//             ctx = ctx->getParent();
//         } else {// autorisé au root
//             return current;
//         }
//     }

//     return current;
// }

void BaseNodeContext::ensureConnectionVisible(BaseConnectable* src, BaseConnectable* dst) {
    if (!src || !dst) return;

    // Contexte des connectables
    auto ctx_src = src->getConnectableOwner()->getContainerContext();
    auto ctx_dst = dst->getConnectableOwner()->getContainerContext();

    if (!ctx_src || !ctx_dst) return;

    // Trouver le Lowest Common Ancestor
    auto lca = ContainerContext::findLCA(ctx_src, ctx_dst);

    // --- OUTPUT SIDE ---
    ContainerContext* ctx = ctx_src;
    while (ctx && ctx != lca)
    {
        auto nctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!nctx) break;

        BaseNodeContext* parent_ctx = dynamic_cast<BaseNodeContext*>(ctx->getParent());
        if (!parent_ctx) break;

        // La création automatique est gérée par resolveUpOutput
        resolveUpOutput(src, parent_ctx);

        ctx = ctx->getParent();
    }

    // --- INPUT SIDE ---
    ctx = ctx_dst;
    while (ctx && ctx != lca)
    {
        auto nctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!nctx) break;

        BaseNodeContext* parent_ctx = dynamic_cast<BaseNodeContext*>(ctx->getParent());
        if (!parent_ctx) break;

        // La création automatique est gérée par resolveUpInput
        resolveUpInput(dst, parent_ctx);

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

void BaseNodeContext::addNode(std::shared_ptr<BaseNode> node)
{
    ContainerContext* old_ctx = node->m_context;

    //----------------------------------
    // attach node
    //----------------------------------

    node->m_context = this;
    m_nodes.push_back(node);

    if (!old_ctx)
        return;

    auto root = Context::getRootContext();

    //----------------------------------
    // collect connections
    //----------------------------------

    std::vector<Connection> connections;

    for (auto n : root->getAllNodes())
    {
        if (n == node.get())
            continue;

        for (auto c : node->getConnectable())
        for (auto c_to : n->getConnectable())
        {
            if (c->isConnectedTo(c_to))
                connections.push_back({c, c_to});

            if (c_to->isConnectedTo(c))
                connections.push_back({c_to, c});
        }
    }

    //----------------------------------
    // ensure visibility
    //----------------------------------

    for (auto& conn : connections)
        ensureConnectionVisible(conn.src, conn.dst);

    //----------------------------------
    // cleanup proxies safely
    //----------------------------------

    std::vector<InputProxy*> inputs;
    std::vector<OutputProxy*> outputs;

    for (auto p : inputProxies())
        inputs.push_back(p);

    for (auto p : outputProxies())
        outputs.push_back(p);

    for (auto p : inputs)
        cleanupProxy(p);

    for (auto p : outputs)
        cleanupProxy(p);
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

void BaseNode::setContainerContext(ContainerContext* o)
{
    if (m_context == o)
        return;

    if (m_context)
    {
        auto sptr = m_context->getNodeSptr(this);

        if (sptr)
        {
            m_context->delNode(sptr);
            m_context = nullptr;

            if (o)
                o->addNode(sptr);
        }
        else
        {
            if (o)
                o->addNode(std::shared_ptr<BaseNode>(this));
        }
    }
    else
    {
        if (o)
            o->addNode(std::shared_ptr<BaseNode>(this));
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
