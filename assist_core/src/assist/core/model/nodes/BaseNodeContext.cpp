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

bool BaseNodeContext::isStaticProxy(const BaseProxy* proxy) const {
    for (const auto& p : m_static_proxy_input) if (p.get() == proxy) return true;
    for (const auto& p : m_static_proxy_output) if (p.get() == proxy) return true;
    return false;
}

void BaseNodeContext::setProxyStatic(BaseProxy* proxy, bool value) {
    const auto transfer = [proxy, value](auto& dynamic, auto& fixed) {
        auto& from = value ? dynamic : fixed;
        auto& to = value ? fixed : dynamic;
        auto it = std::find_if(from.begin(), from.end(),
                              [proxy](const auto& p) { return p.get() == proxy; });
        if (it != from.end()) {
            to.insert(*it);
            from.erase(it);
        }
    };
    transfer(m_proxy_input, m_static_proxy_input);
    transfer(m_proxy_output, m_static_proxy_output);
}

bool BaseNodeContext::proxyNameExists(const std::string & id) const {
    for (auto p : inputProxies()) if (p->getName() == id) return true;
    for (auto p : outputProxies()) if (p->getName() == id) return true;

    for (auto* p : inputLinkMultiplex()) if (p->getName() == id) return true;
    for (auto* p : outputLinkMultiplex()) if (p->getName() == id) return true;

    for (auto* p : inputSignalMultiplex()) if (p->getName() == id) return true;
    for (auto* p : outputSignalMultiplex()) if (p->getName() == id) return true;

    return false;
}


void BaseNodeContext::local_unExportInput(BaseConnectable * in) {
    BaseNodeContext* current = this;
    while (current) {
        const auto erase = [in](auto& proxies) {
            auto pos = std::find_if(proxies.begin(), proxies.end(), [in](const auto& p) { return p->getConnectable() == in; });
            if (pos != proxies.end()) proxies.erase(pos);
        };
        erase(current->m_proxy_input);
        erase(current->m_static_proxy_input);
        current = dynamic_cast<BaseNodeContext*>(current->getParent());
    }
}

void BaseNodeContext::local_unExportOutput(BaseConnectable * out) {
    BaseNodeContext* current = this;
    while (current) {
        const auto erase = [out](auto& proxies) {
            auto pos = std::find_if(proxies.begin(), proxies.end(), [out](const auto& p) { return p->getConnectable() == out; });
            if (pos != proxies.end()) proxies.erase(pos);
        };
        erase(current->m_proxy_output);
        erase(current->m_static_proxy_output);
        current = dynamic_cast<BaseNodeContext*>(current->getParent());
    }
}


// void BaseNodeContext::unExportInput(BaseConnectable * in) {
//     if (! isDynamicExport()) return;

//     // 1) Prevent to unexport proxy if we are connected outside
//     for (auto* n : core::RootContext::getRootContext()->getNodes()) {
//         for (auto conn : n->getConnections()) {
//             auto* a = conn->first;
//             auto* b = conn->second;

//             if (a == in && b->getConnectableOwner()->getContainerContext() != this) return;
//             if (b == in && a->getConnectableOwner()->getContainerContext() != this) return;
//         }
//     }
//     local_unExportInput(in);
// }

// void BaseNodeContext::unExportOutput(BaseConnectable * out) {
//     if (! isDynamicExport()) return;

//     // 1) Prevent to unexport proxy if we are connected outside
//     for (auto* n : core::RootContext::getRootContext()->getNodes()) {
//         for (auto conn : n->getConnections()) {
//             auto* a = conn->first;
//             auto* b = conn->second;

//             if (a == out && b->getConnectableOwner()->getContainerContext() != this) return;
//             if (b == out && a->getConnectableOwner()->getContainerContext() != this) return;
//         }
//     }
//     local_unExportOutput(out);
// }

void BaseNodeContext::unExportInput(BaseConnectable* in)
{
    if (!isDynamicExport())
        return;
    // A runtime edit must not remove an interface owned by C++ component
    // initialization. Child deletion still uses local_unExportInput().
    if (auto * proxy = findExportedAsInput(in);
        proxy && proxy->getOrigin() == BaseProxy::Origin::Component)
        return;

    auto isInside = [this](BaseConnectable* c) {
        auto* owner = c->getConnectableOwner();
        return owner && this->isChild(owner);
    };

    // Prevent unexport only if the connectable is actually
    // connected across THIS context boundary.
    for (auto* n : core::RootContext::getRootContext()->getNodes()) {
        for (auto conn : n->getConnections()) {
            auto* a = conn->first;
            auto* b = conn->second;

            if (a == in && !isInside(b))
                return;

            if (b == in && !isInside(a))
                return;
        }
    }

    local_unExportInput(in);
}


void BaseNodeContext::unExportOutput(BaseConnectable* out)
{
    if (!isDynamicExport())
        return;
    if (auto * proxy = findExportedAsOutput(out);
        proxy && proxy->getOrigin() == BaseProxy::Origin::Component)
        return;

    auto isInside = [this](BaseConnectable* c) {
        auto* owner = c->getConnectableOwner();
        return owner && this->isChild(owner);
    };

    for (auto* n : core::RootContext::getRootContext()->getNodes()) {
        for (auto conn : n->getConnections()) {
            auto* a = conn->first;
            auto* b = conn->second;

            if (a == out && !isInside(b))
                return;

            if (b == out && !isInside(a))
                return;
        }
    }

    local_unExportOutput(out);
}

void BaseNodeContext::moveStaticNode(const std::shared_ptr<BaseNode>& node) {
    if (!node) return;
    if (node->getContainerContext() == this) {
        // Explicit adoption within the same context changes membership only.
        auto it = std::find(m_nodes.begin(), m_nodes.end(), node);
        if (it != m_nodes.end()) {
            m_static_nodes.push_back(*it);
            m_nodes.erase(it);
        }
        return;
    }
    moveNodesImpl({node}, true);
}

bool BaseNodeContext::transferStaticNode(BaseNode* node) {
    if (!node || !node->isComponentOwned()) return false;
    auto* source = dynamic_cast<BaseNodeContext*>(node->getContainerContext());
    if (!source) return false;
    auto owned = source->findNodeSptr(node);
    if (!owned) return false;
    moveStaticNode(owned);
    return node->getContainerContext() == this && node->isComponentOwned();
}

void BaseNodeContext::storeNodeSPtr(std::shared_ptr<BaseNode> node) {
    storeNode(std::move(node), false);
}

void BaseNodeContext::storeStaticNodeSPtr(std::shared_ptr<BaseNode> node) {
    storeNode(std::move(node), true);
}

void BaseNodeContext::storeNode(std::shared_ptr<BaseNode> node, bool staticInsertion) {
    if (!node) return;

    const std::string currentName = node->getName();
    node->d_name.beginEdit().update(makeUniqueName(currentName.empty() ? node->getClassName() : currentName));
    node->d_name.endEdit();

    (staticInsertion ? m_static_nodes : m_nodes).push_back(node);

    for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
        it->second->notify_add(node.get());
    }
}

void BaseNodeContext::delNodeSPtr(std::shared_ptr<BaseNode> node) {
    node->m_context = NULL; // disable tasks

    std::vector<InputProxy*> input_proxies; // it's important to copy in a tmp struct, since unExportInput can invalidate the proxy iterable
    for (auto p : inputProxies()) {
        if (node->isChild(p->getConnectable()->getConnectableOwner())) {
            input_proxies.push_back(p);
        }
    }

    std::vector<OutputProxy*> output_proxies;
    for (auto p : outputProxies()) {
        if (node->isChild(p->getConnectable()->getConnectableOwner())) {
            output_proxies.push_back(p);
        }
    }

    for (auto p : input_proxies) {
        local_unExportInput(p->getConnectable());
    }

    for (auto p : output_proxies) {
        local_unExportOutput(p->getConnectable());
    }

    const auto erase = [&node](auto& nodes) {
        nodes.erase(std::remove(nodes.begin(), nodes.end(), node), nodes.end());
    };
    erase(m_nodes);
    erase(m_static_nodes);

    for (auto it=m_fast_access.cbegin();it!=m_fast_access.cend();it++) {
        it->second->notify_del(node.get());
    }

}

InputProxy* BaseNodeContext::findExportedAsInput(const BaseConnectable* c) const {
    for (auto* in : inputProxies())
    {
        if (in->getConnectable() == c)
            return in;
    }
    return nullptr;
}

OutputProxy* BaseNodeContext::findExportedAsOutput(const BaseConnectable *c) const
{
    for (auto* out : outputProxies())
    {
        if (out->getConnectable() == c)
            return out;
    }
    return nullptr;
}


BaseMultiplexorLinkInputAccessor * BaseNodeContext::findLinkInputMultiplex(const std::string & name) {
    for (auto* mp : inputLinkMultiplex()) {
        if (mp->getName() == name) return mp;
    }
    return NULL;
}

BaseMultiplexorSignalInputAccessor * BaseNodeContext::findSignalInputMultiplex(const std::string & name) {
    for (auto* mp : inputSignalMultiplex()) {
        if (mp->getName() == name) return mp;
    }
    return NULL;
}

BaseMultiplexorLinkOutputAccessor * BaseNodeContext::findLinkOutputMultiplex(const std::string & name) {
    for (auto* mp : outputLinkMultiplex()) {
        if (mp->getName() == name) return mp;
    }
    return NULL;
}

BaseMultiplexorSignalOutputAccessor * BaseNodeContext::findSignalOutputMultiplex(const std::string & name) {
    for (auto* mp : outputSignalMultiplex()) {
        if (mp->getName() == name) return mp;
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

// bool BaseNodeContext::exportInputFrom(BaseConnectable * c, BaseNodeContext * target, const std::string & name) {
//     if (!isDynamicExport()) return false;

//     core::ContainerContext * ctx = this;
//     while (ctx != NULL) {
//         auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
//         if (! node_ctx) return false;

//         if (node_ctx == target) return BaseNodeContext::local_exportInput(node_ctx, c,name);
//         else BaseNodeContext::local_exportInput(node_ctx, c,name);

//         ctx = ctx->getParent();
//     }
//     return true;
// }

// bool BaseNodeContext::exportOutputFrom(BaseConnectable * c,BaseNodeContext * target,const std::string & name) {
//     if (!isDynamicExport()) return false;

//     core::ContainerContext * ctx = this;
//     while (ctx != NULL) {
//         auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
//         if (! node_ctx) return false;

//         if (node_ctx == target) return BaseNodeContext::local_exportOutput(node_ctx,c,name);
//         else BaseNodeContext::local_exportOutput(node_ctx,c,name);

//         ctx = ctx->getParent();
//     }
//     return true;
// }


bool BaseNodeContext::exportInputFrom(BaseConnectable* c,BaseNodeContext* target,const std::string& name,bool existingConnection) {
    BaseNodeContext* ctx = this;

    while (ctx) {

        // Existing proxy => boundary already crossed.
        if (!ctx->findExportedAsInput(c)) {

            // No proxy: we may only create one dynamically.
            if (!ctx->isDynamicExport() && !existingConnection)
                return false;

            if (!ctx->local_exportInput(c, name))
                return false;
        }

        if (ctx == target)
            return true;

        ctx = dynamic_cast<BaseNodeContext*>(ctx->getParent());
    }

    return false;
}


bool BaseNodeContext::exportOutputFrom(BaseConnectable* c,BaseNodeContext* target,const std::string& name,bool existingConnection) {
    BaseNodeContext* ctx = this;

    while (ctx) {

        // Existing proxy => boundary already crossed.
        if (!ctx->findExportedAsOutput(c)) {

            // No proxy: we may only create one dynamically.
            if (!ctx->isDynamicExport() && !existingConnection)
                return false;

            if (!ctx->local_exportOutput(c, name))
                return false;
        }

        if (ctx == target)
            return true;

        ctx = dynamic_cast<BaseNodeContext*>(ctx->getParent());
    }

    return false;
}

}
