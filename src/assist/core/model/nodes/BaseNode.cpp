#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {

bool BaseNodeContext::isMultiplexedInput(core::BaseConnectable* s, const BaseMultiplexProxy * m) {
    auto prox = findExportedAsInput(s);
    if (prox == NULL) return false;
    return prox->getMultiplex() == m;
}

bool BaseNodeContext::isMultiplexedOutput(core::BaseConnectable* s, const BaseMultiplexProxy * m) {
    auto prox = findExportedAsOutput(s);
    if (prox == NULL) return false;
    return prox->getMultiplex() == m;
}

bool BaseNodeContext::local_exportInput(BaseConnectable * c, std::string name) {
    if (findExportedAsInput(c)) return true;

    std::shared_ptr<InputProxy> res;
    if(name.empty()) res = std::make_shared<InputProxy>(c,this, makeUniqueProxyName(c->getName()));
    else res = std::make_shared<InputProxy>(c, this, makeUniqueProxyName(name));

    m_proxy_input.insert(res);
    return true;
}

bool BaseNodeContext::local_exportOutput(BaseConnectable * c, std::string name) {
    if (findExportedAsOutput(c)) return true;

    std::shared_ptr<OutputProxy> res;
    if(name.empty()) res = std::make_shared<OutputProxy>(c, this, makeUniqueProxyName(c->getName()));
    else res = std::make_shared<OutputProxy>(c, this, makeUniqueProxyName(name));

    m_proxy_output.insert(res);
    return true;
}

bool BaseNodeContext::proxyNameExists(const std::string & id) const {
    for (auto p : m_proxy_input) if (p->getName() == id) return true;
    for (auto p : m_proxy_output) if (p->getName() == id) return true;

    for (auto p : m_multiplex_link_inputs) if (p->getName() == id) return true;
    for (auto p : m_multiplex_link_outputs) if (p->getName() == id) return true;

    for (auto p : m_multiplex_signal_inputs) if (p->getName() == id) return true;
    for (auto p : m_multiplex_signal_outputs) if (p->getName() == id) return true;

    return false;
}


void BaseNodeContext::unExportInput(BaseConnectable * in) {
    // // 1) Collecte des contextes non supprimables
    // std::unordered_set<BaseNodeContext*> keepContexts;
    // // keepContexts.insert(this);
    // for (auto n : Context::getRootContext()->getNodes()) {
    //     for (auto c : n->getConnections()) {
    //         if (c->first != in && c->second != in) continue;

    //         BaseConnectable* other = (c->first == in) ? c->second : c->first;

    //         auto srcCtx = in->getConnectableOwner()->getContainerContext();
    //         auto dstCtx = other->getConnectableOwner()->getContainerContext();
    //         auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    //         if (!lca) continue;

    //         // chemins vers LCA
    //         BaseNodeContext* nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
    //         while (nodeSrc && nodeSrc != lca) {
    //             keepContexts.insert(nodeSrc);
    //             nodeSrc = dynamic_cast<BaseNodeContext*>(nodeSrc->getParent());
    //         }

    //         BaseNodeContext* nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
    //         while (nodeDst && nodeDst != lca) {
    //             keepContexts.insert(nodeDst);
    //             nodeDst = dynamic_cast<BaseNodeContext*>(nodeDst->getParent());
    //         }
    //     }
    // }

    // std::cout << "FOUND : " << keepContexts.size() << " context crossed by connection " << std::endl;

    if (! isDynamicExport()) return;

    // 2) Remonter et supprimer les proxies tant que le contexte n'est pas dans keepContexts
    BaseNodeContext* current = this;
    while (current) {
        auto pos = std::find_if(current->m_proxy_input.begin(),current->m_proxy_input.end(),[in](auto & p) { return p->getConnectable() == in; });
        if (pos != current->m_proxy_input.end()) current->m_proxy_input.erase(pos);
        current = dynamic_cast<BaseNodeContext*>(current->getParent());
    }
}

void BaseNodeContext::unExportOutput(BaseConnectable * out) {
    // // 1) Collecte des contextes non supprimables
    // std::unordered_set<BaseNodeContext*> keepContexts;
    // // keepContexts.insert(this);
    // for (auto n : Context::getRootContext()->getNodes()) {
    //     for (auto c : n->getConnections()) {
    //         if (c->first != out && c->second != out) continue;

    //         BaseConnectable* other = (c->first == out) ? c->second : c->first;

    //         auto srcCtx = out->getConnectableOwner()->getContainerContext();
    //         auto dstCtx = other->getConnectableOwner()->getContainerContext();
    //         auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    //         if (!lca) continue;

    //         // chemins vers LCA
    //         BaseNodeContext* nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
    //         while (nodeSrc && nodeSrc != lca) {
    //             keepContexts.insert(nodeSrc);
    //             nodeSrc = dynamic_cast<BaseNodeContext*>(nodeSrc->getParent());
    //         }

    //         BaseNodeContext* nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
    //         while (nodeDst && nodeDst != lca) {
    //             keepContexts.insert(nodeDst);
    //             nodeDst = dynamic_cast<BaseNodeContext*>(nodeDst->getParent());
    //         }
    //     }
    // }

    // std::cout << "FOUND : " << keepContexts.size() << " context crossed by connection " << std::endl;

    if (! isDynamicExport()) return;

    // 2) Remonter et supprimer les proxies tant que le contexte n'est pas dans keepContexts
    BaseNodeContext* current = this;
    while (current) {
        auto pos = std::find_if(current->m_proxy_output.begin(),current->m_proxy_output.end(),[out](auto & p) { return p->getConnectable() == out; });
        if (pos != current->m_proxy_output.end()) current->m_proxy_output.erase(pos);
        current = dynamic_cast<BaseNodeContext*>(current->getParent());
    }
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

InputProxy* BaseNodeContext::findExportedAsInput(const BaseConnectable* c) const {
    for (auto in : m_proxy_input)
    {
        if (in->getConnectable() == c)
            return in.get();
    }
    return nullptr;
}

OutputProxy* BaseNodeContext::findExportedAsOutput(const BaseConnectable *c) const
{
    for (auto out : m_proxy_output)
    {
        if (out->getConnectable() == c)
            return out.get();
    }
    return nullptr;
}


BaseMultiplexorLinkInputAccessor * BaseNodeContext::findLinkInputMultiplex(const std::string & name) {
    for (auto mp : m_multiplex_link_inputs) {
        if (mp->getName() == name) return mp.get();
    }
    return NULL;
}

BaseMultiplexorSignalInputAccessor * BaseNodeContext::findSignalInputMultiplex(const std::string & name) {
    for (auto mp : m_multiplex_signal_inputs) {
        if (mp->getName() == name) return mp.get();
    }
    return NULL;
}

BaseMultiplexorLinkOutputAccessor * BaseNodeContext::findLinkOutputMultiplex(const std::string & name) {
    for (auto mp : m_multiplex_link_outputs) {
        if (mp->getName() == name) return mp.get();
    }
    return NULL;
}

BaseMultiplexorSignalOutputAccessor * BaseNodeContext::findSignalOutputMultiplex(const std::string & name) {
    for (auto mp : m_multiplex_signal_outputs) {
        if (mp->getName() == name) return mp.get();
    }
    return NULL;
}

bool BaseNodeContext::canMultiplexInput(core::BaseConnectable* s, const BaseMultiplexProxy*, std::stringstream* err) {
    auto proxy = findExportedAsInput(s);
    if (proxy) return true;

    if(!isDynamicExport()) {
        if (err) *err << "Multiplex input failed: block does not support dynamic multiplexing.";
        return false;
    }

    return s->canExportInputToContext(this, err);
}

bool BaseNodeContext::canMultiplexOutput(core::BaseConnectable* s, const BaseMultiplexProxy*, std::stringstream* err) {
    auto proxy = findExportedAsOutput(s);
    if (proxy) return true;

    if(!isDynamicExport()) {
        if (err) *err << "Multiplex output failed: block does not support dynamic multiplexing.";
        return false;
    }


    return s->canExportOutputToContext(this, err);
}

bool BaseNodeContext::canExportInputFrom(const BaseConnectable *c, BaseNodeContext *target, std::stringstream* err) {
    if (!findExportedAsInput(c)) {
        if (!isDynamicExport()) {
            if (err) *err << "Export input failed: dynamic export not allowed.";
            return false;
        }
    }

    if (this == target) return true;

    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) {
        if (err) *err << "Export input failed: invalid parent context.";
        return false;
    }

    return BaseNodeContext::canExportInputFrom(parent, c, target, err);
}

bool BaseNodeContext::canExportOutputFrom(const BaseConnectable *c, BaseNodeContext *target, std::stringstream* err) {
    if (!findExportedAsOutput(c)) {
        if (!isDynamicExport()) {
            if (err) *err << "Export output failed: dynamic export not allowed.";
            return false;
        }
    }

    if (this == target) return true;

    auto parent = dynamic_cast<BaseNodeContext*>(getParent());
    if (!parent) {
        if (err) *err << "Export output failed: invalid parent context.";
        return false;
    }

    return BaseNodeContext::canExportOutputFrom(parent, c, target, err);
}


BaseMultiplexorLinkInputAccessor * BaseNodeContext::createLinkInputMultiplex(const std::string & name) {
    if (!isDynamicExport()) return NULL;
    std::shared_ptr<BaseMultiplexorLinkInputAccessor> res(new LinkInputMultiplexor(this,makeUniqueProxyName(name)));
    m_multiplex_link_inputs.insert(res);
    return res.get();
}

BaseMultiplexorSignalInputAccessor * BaseNodeContext::createSignalInputMultiplex(const std::string & name) {
    if (!isDynamicExport()) return NULL;
    std::shared_ptr<BaseMultiplexorSignalInputAccessor> res(new SignalInputMultiplexor(this,makeUniqueProxyName(name)));
    m_multiplex_signal_inputs.insert(res);
    return res.get();
}

BaseMultiplexorLinkOutputAccessor * BaseNodeContext::createLinkOutputMultiplex(const std::string & name) {
    if (!isDynamicExport()) return NULL;
    std::shared_ptr<BaseMultiplexorLinkOutputAccessor> res(new LinkOutputMultiplexor(this,makeUniqueProxyName(name)));
    m_multiplex_link_outputs.insert(res);
    return res.get();
}

BaseMultiplexorSignalOutputAccessor * BaseNodeContext::createSignalOutputMultiplex(const std::string & name) {
    if (!isDynamicExport()) return NULL;
    std::shared_ptr<BaseMultiplexorSignalOutputAccessor> res(new SignalOutputMultiplexor(this,makeUniqueProxyName(name)));
    m_multiplex_signal_outputs.insert(res);
    return res.get();
}

bool BaseNodeContext::addMultiplexInput(core::BaseConnectable* s,BaseMultiplexProxy * m) {
    if (!isDynamicExport()) return false;

    s->exportInputToContext(this);
    auto prox = findExportedAsInput(s);
    if (!prox) return false;
    prox->m_multiplex = m;
    return true;
}

bool BaseNodeContext::delMultiplexInput(core::BaseConnectable* s,BaseMultiplexProxy * m) {
    if (!isDynamicExport()) return false;

    auto prox = findExportedAsInput(s);
    if (!prox) return false;
    if (prox->getMultiplex() != m) return false;
    prox->m_multiplex = NULL;
    return true;
}

bool BaseNodeContext::addMultiplexOutput(core::BaseConnectable* s,BaseMultiplexProxy * m) {
    if (!isDynamicExport()) return false;

    s->exportOutputToContext(this);
    auto prox = findExportedAsOutput(s);
    if (!prox) return false;
    prox->m_multiplex = m;
    return true;
}

bool BaseNodeContext::delMultiplexOutput(core::BaseConnectable* s,BaseMultiplexProxy * m) {
    if (!isDynamicExport()) return false;

    auto prox = findExportedAsOutput(s);
    if (!prox) return false;
    if (prox->getMultiplex() != m) return false;
    prox->m_multiplex = NULL;
    return true;
}

void BaseNodeContext::setProxyMultiplex(BaseProxy * p,BaseMultiplexProxy * m) {
    p->setMultiplex(m);
}

bool BaseNodeContext::exportInputFrom(BaseConnectable * c, BaseNodeContext * target, const std::string & name) {
    if (!isDynamicExport()) return false;

    core::ContainerContext * ctx = this;
    while (ctx != NULL) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (! node_ctx) return false;

        if (node_ctx == target) return BaseNodeContext::local_exportInput(node_ctx, c,name);
        else BaseNodeContext::local_exportInput(node_ctx, c,name);

        ctx = ctx->getParent();
    }
    return true;
}

bool BaseNodeContext::exportOutputFrom(BaseConnectable * c,BaseNodeContext * target,const std::string & name) {
    if (!isDynamicExport()) return false;

    core::ContainerContext * ctx = this;
    while (ctx != NULL) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (! node_ctx) return false;

        if (node_ctx == target) return BaseNodeContext::local_exportOutput(node_ctx,c,name);
        else BaseNodeContext::local_exportOutput(node_ctx,c,name);

        ctx = ctx->getParent();
    }
    return true;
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
