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
    if (this == target) return isExportedAsInput(c);

    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) return nullptr;

    // crée proxy dans ce contexte
    auto proxy = local_exportInput(c, name);

    if (!proxy) return nullptr;

    return parent->exportInputFrom(c, target, name);
}

bool BaseNodeContext::canExportOutputFrom(const BaseConnectable *c, BaseNodeContext * target) {
    if (! canDynamicExport()) return false;

    if (this == target) return true;
    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) return false;

    return parent->canExportOutputFrom(c, target);
}

OutputProxy * BaseNodeContext::exportOutputFrom(BaseConnectable * c,BaseNodeContext * target,const std::string & name)
{
    if (this == target) return isExportedAsOutput(c);

    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) return nullptr;

    auto proxy = local_exportOutput(c, name);
    if (!proxy) return nullptr;
    return parent->exportOutputFrom(c, target, name);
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

    // //----------------------------------
    // // 2) check if node can be moved
    // //----------------------------------
    // node->m_context = this; // temp affect the context to check if pin can be exported !
    // for (auto& conn : connections) {
    //     auto ctx1 = conn.a->getConnectableOwner()->getContainerContext();
    //     auto ctx2 = conn.b->getConnectableOwner()->getContainerContext();
    //     auto lca = ContainerContext::findLCA(ctx1, ctx2);

    //     // déterminer l’avant-dernier LCA : le fils du LCA vers chaque node
    //     ContainerContext* lastCtxA = ctx1;
    //     while (lastCtxA && lastCtxA->getParent() != lca) lastCtxA = lastCtxA->getParent();
    //     ContainerContext* lastCtxB = ctx2;
    //     while (lastCtxB && lastCtxB->getParent() != lca) lastCtxB = lastCtxB->getParent();

    //     bool canMove = true;
    //     ContainerContext* ctx = this;
    //     while (ctx && ctx != lca) {
    //         auto nodeCtx = dynamic_cast<BaseNodeContext*>(ctx);
    //         if (!nodeCtx) break;

    //         // Tester les deux combinaisons pour le sens de la connexion
    //         bool ok = (conn.a->canExportInputToContext(nodeCtx) && conn.b->canExportOutputToContext(nodeCtx)) ||
    //                   (conn.a->canExportOutputToContext(nodeCtx) && conn.b->canExportInputToContext(nodeCtx));
    //         if (!ok) {
    //             canMove = false;
    //             break;
    //         }
    //         ctx = ctx->getParent();
    //     }

    //     if (!canMove) {
    //         node->m_context = old_ctx; // temp affect the context to check if pin can be exported !
    //         std::cerr << "Cannot move node, proxy export blocked" << std::endl;
    //         return;
    //     }
    // }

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

    // //----------------------------------
    // // 5) export proxies for all connections
    // //----------------------------------
    // for (auto& conn : connections) {
    //     auto ctx1 = conn.a->getConnectableOwner()->getContainerContext();
    //     auto ctx2 = conn.b->getConnectableOwner()->getContainerContext();
    //     auto lca = ContainerContext::findLCA(ctx1, ctx2);

    //     if (!lca) continue;

    //     // Exporter jusqu’aux fils du LCA, jamais au root
    //     ContainerContext* lastCtxA = ctx1;
    //     while (lastCtxA && lastCtxA->getParent() != lca) lastCtxA = lastCtxA->getParent();
    //     ContainerContext* lastCtxB = ctx2;
    //     while (lastCtxB && lastCtxB->getParent() != lca) lastCtxB = lastCtxB->getParent();

    //     // Export du côté A vers le LCA
    //     BaseNodeContext::resolveUpOutput(conn.a, lastCtxA);
    //     BaseNodeContext::resolveUpInput(conn.a, lastCtxA);

    //     // Export du côté B vers le LCA
    //     BaseNodeContext::resolveUpOutput(conn.b, lastCtxB);
    //     BaseNodeContext::resolveUpInput(conn.b, lastCtxB);
    // }
}

void BaseNodeContext::delNode(std::shared_ptr<BaseNode> node)
{
    m_nodes.erase(
        std::remove(m_nodes.begin(), m_nodes.end(), node),
        m_nodes.end()
    );

    // for (auto c : node->getConnectable())
    // {
    //     if (isExportedAsInput(c))
    //         unExportInput(c);

    //     if (isExportedAsOutput(c))
    //         unExportOutput(c);
    // }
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
