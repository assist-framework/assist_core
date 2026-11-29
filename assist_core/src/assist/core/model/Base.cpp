#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {



void ContainerContext::moveNodes(const std::vector<std::shared_ptr<BaseNode>>& requested) {
    moveNodesImpl(requested, false);
}

void ContainerContext::moveNodesImpl(const std::vector<std::shared_ptr<BaseNode>>& requested,
                                     bool staticInsertion) {
    // Preflight against a projected hierarchy. No live parent pointers, names,
    // ownership containers or proxies are changed until the plan is accepted.
    std::vector<std::shared_ptr<BaseNode>> nodes;
    std::unordered_map<BaseNode*, ContainerContext*> old_contexts;
    for (const auto& node : requested) {
        if (!node) {
            std::cerr << "Cannot move a null node.\n";
            return;
        }
        if (node->m_context == this) continue;
        // Ordinary scene reparenting cannot steal constructor-owned helpers.
        // A C++ component may explicitly transfer such a helper to another
        // static owner (e.g. the asynchronous solver decorator).
        if (node->isComponentOwned() && !staticInsertion) {
            std::cerr << "Cannot reparent a statically declared node.\n";
            return;
        }
        if (staticInsertion && node->m_context && !node->isComponentOwned()) {
            std::cerr << "Cannot statically adopt a dynamic node from another context.\n";
            return;
        }
        if (old_contexts.emplace(node.get(), node->m_context).second)
            nodes.push_back(node);
    }
    if (nodes.empty()) return;
    if (staticInsertion && !dynamic_cast<BaseNodeContext*>(this)) return;

    for (const auto& node : nodes) {
        // The destination must not be the node itself or one of its descendants.
        if (auto* container = dynamic_cast<ContainerContext*>(node.get());
            container && isParent(container)) {
            std::cerr << "Cannot move a context inside itself or its descendant.\n";
            return;
        }
        // Reject overlapping selections rather than implicitly flattening a tree.
        for (const auto& other : nodes) {
            if (other != node && other->isChild(node.get())) {
                std::cerr << "Cannot move an ancestor and its descendant in one batch.\n";
                return;
            }
        }
        if (node->m_context && !staticInsertion &&
            !dynamic_cast<BaseDataNode*>(node.get()) &&
            !ObjectFactory::allows(node.get(), this)) {
            std::cerr << "Cannot move node '" << node->getName()
                      << "' to context '" << getName()
                      << "': its component type is not accepted by this context.\n";
            return;
        }
    }

    const auto movingRoot = [&](BaseConnectableOwner* owner) -> BaseNode* {
        if (!owner) return nullptr;
        for (const auto& node : nodes)
            if (node->isChild(owner)) return node.get();
        return nullptr;
    };

    const auto projectedParent = [&](ContainerContext* context) -> ContainerContext* {
        if (auto* node = dynamic_cast<BaseNode*>(context);
            node && old_contexts.count(node)) return this;
        return context->getParent();
    };

    const auto projectedContext = [&](BaseConnectableOwner* owner) -> ContainerContext* {
        auto* current = owner->getContainerContext();
        auto* node = movingRoot(owner);
        // Internal descendants retain their immediate context. Only the selected
        // root (and its own endpoints) changes its immediate parent.
        if (node && current == old_contexts.at(node)) return this;
        return current;
    };

    const auto ancestry = [&](ContainerContext* context) {
        std::vector<ContainerContext*> path;
        for (; context; context = projectedParent(context))
            path.push_back(context);
        return path;
    };

    struct PlannedExport {
        BaseNodeContext* context;
        BaseConnectable* endpoint;
        bool input;
    };
    std::vector<PlannedExport> exports;

    // Deleting a node from a context can remove its proxies all the way up
    // the old ancestry. Do not count these as available in the final state.
    const auto survivesDetach = [&](BaseNodeContext* context,
                                    BaseConnectable* endpoint, bool input) {
        auto* moving = movingRoot(endpoint->getConnectableOwner());
        if (!moving) return true;
        auto* old = dynamic_cast<BaseNodeContext*>(old_contexts.at(moving));
        if (!old) return true;
        const bool removed = input ? old->findExportedAsInput(endpoint) != nullptr
                                   : old->findExportedAsOutput(endpoint) != nullptr;
        if (!removed) return true;
        for (ContainerContext* ancestor = old; ancestor; ancestor = ancestor->getParent())
            if (ancestor == context) return false;
        return true;
    };

    const auto planDirection = [&](BaseConnectable* input, BaseConnectable* output,
                                   std::vector<PlannedExport>& planned) {
        if (!input->isInputConnectable() || !output->isOutputConnectable())
            return false;
        auto dst = ancestry(projectedContext(input->getConnectableOwner()));
        auto src = ancestry(projectedContext(output->getConnectableOwner()));
        if (dst.empty() || src.empty() || dst.back() != src.back()) return false;
        // Strip their common ancestry, leaving only the boundaries to cross.
        while (!dst.empty() && !src.empty() && dst.back() == src.back()) {
            dst.pop_back();
            src.pop_back();
        }
        const auto planSide = [&](const std::vector<ContainerContext*>& path,
                                  BaseConnectable* endpoint, bool in) {
            for (auto* boundary : path) {
                auto* context = dynamic_cast<BaseNodeContext*>(boundary);
                if (!context) return false;
                const bool exists = in ? context->findExportedAsInput(endpoint) != nullptr
                                       : context->findExportedAsOutput(endpoint) != nullptr;
                if (exists && survivesDetach(context, endpoint, in)) continue;
                if (!context->isDynamicExport()) return false;
                planned.push_back({context, endpoint, in});
            }
            return true;
        };
        return planSide(dst, input, true) && planSide(src, output, false);
    };

    const auto planConnection = [&](const Connection& conn) {
        if (!conn.first || !conn.second) return false;
        auto* a = conn.first->getConnectableOwner();
        auto* b = conn.second->getConnectableOwner();
        if (!a || !b) return false;
        if (!movingRoot(a) && !movingRoot(b)) return true;
        std::vector<PlannedExport> planned;
        if (!planDirection(conn.first, conn.second, planned)) {
            planned.clear();
            if (!planDirection(conn.second, conn.first, planned)) return false;
        }
        exports.insert(exports.end(), planned.begin(), planned.end());
        return true;
    };

    // Include detached constructor-owned subgraphs as well as the global
    // scene. Duplicate connection observations are harmless: exports are
    // idempotent for the same endpoint and direction.
    const auto planNodeConnections = [&](BaseNode* node) {
        for (auto connection : node->getConnections())
            if (!planConnection(*connection)) return false;
        return true;
    };
    for (auto connection : RootContext::getRootContext()->getAllConnections()) {
        if (!planConnection(*connection)) {
            std::cerr << "Cannot move nodes: invalid projected connection path.\n";
            return;
        }
    }
    for (const auto& node : nodes) {
        if (!planNodeConnections(node.get())) {
            std::cerr << "Cannot move nodes: invalid projected connection path.\n";
            return;
        }
    }

    // Commit the accepted hierarchy. As in the existing API, callbacks and
    // allocations are assumed not to throw or mutate the hierarchy reentrantly.
    for (auto& n : nodes) {
        auto old_ctx = old_contexts.at(n.get());
        if (old_ctx) old_ctx->delNodeSPtr(n);
        n->m_context = this;
        if (staticInsertion)
            static_cast<BaseNodeContext*>(this)->storeStaticNodeSPtr(n);
        else
            storeNodeSPtr(n);

        //Finalize the node => The node is in the context, and is now valid
        if (! old_ctx) {
            //this method is call after full construction of object
            //it can be used to install task or check validity of data

            for (auto p : n->getParams()) p->update_validity();
            if (auto * dn = dynamic_cast<core::BaseDataNode*>(n.get())) {
                dn->init_value();
            }
            if (auto * lc = dynamic_cast<core::BaseLinkContainer*>(n.get())) {
                for (auto l : lc->getDataIn()) l->update_validity();
                for (auto l : lc->getDataOut()) l->update_validity();
                for (auto l : lc->getInOutputLinks()) l->update_validity();
            }
            if (auto * tc = dynamic_cast<core::TaskContainer*>(n.get())) {
                for(auto task : tc->getTasks()) task->finalize_policy(task);
            }
        }
    }

    // The preflight already checked every boundary; never bypass its policy
    // just because the underlying connection existed before the move.
    for (const auto& item : exports) {
        if (item.input)
            item.context->local_exportInput(item.endpoint, "");
        else
            item.context->local_exportOutput(item.endpoint, "");
    }
}

void ContainerContext::moveNodes(const std::vector<BaseNode *>& nodes) {
    std::vector<std::shared_ptr<BaseNode> > nodes_to_move;
    for (auto* node : nodes) {
        if (!node) return;
        auto s = node->getNodeSptr();
        if (!s) {
            std::cerr << "Cannot move a node without shared ownership.\n";
            return;
        }
        nodes_to_move.push_back(std::move(s));
    }
    moveNodes(nodes_to_move);
}


void ContainerContext::moveNode(std::shared_ptr<BaseNode> n) {
    std::vector<std::shared_ptr<BaseNode> > nodes_to_move;
    nodes_to_move.push_back(n);
    moveNodes(nodes_to_move);
}

void ContainerContext::moveNode(BaseNode * n) {
    if (!n) return;
    std::vector<std::shared_ptr<BaseNode> > nodes_to_move;
    if (auto s = n->getNodeSptr())
        nodes_to_move.push_back(s);
    else
        std::cerr << "Couldn't move node '" << n->getName() << "' to context '" << getName() << "' : The node has no context, it may be badly initialized.\n";
    moveNodes(nodes_to_move);
}

static inline bool isRoot(ContainerContext* ctx)
{
    return ctx && ctx->getParent() == nullptr;
}

static ContainerContext* childUnderLCA(ContainerContext* ctx, ContainerContext* lca)
{
    if (!ctx) return nullptr;
    if (ctx == lca) return ctx;

    while (ctx && ctx->getParent() && ctx->getParent() != lca)
        ctx = ctx->getParent();

    return ctx;
}

template<class T>
inline T* getObjectFromName(std::string name,const std::vector<T*>& ctx) {
    for (auto it = ctx.cbegin(); it != ctx.cend(); ++it) {
        if ((*it)->getName() == name)
            return (*it);
    }
    return nullptr;
}

template<class T>
inline T* getObjectFromName(std::string name,const std::set<T*>& ctx) {
    for (auto it = ctx.cbegin(); it != ctx.cend(); ++it) {
        if ((*it)->getName() == name)
            return (*it);
    }
    return nullptr;
}

template <typename VEC, typename T>
void doRegister(VEC& vec, T* d) {
    auto it = std::find(vec.begin(), vec.end(), d);
    if (it == vec.end())
        vec.push_back(d);
}

template <typename VEC, typename T>
void doUnregister(VEC& vec, T* d) {
    auto it = std::find(vec.begin(), vec.end(), d);
    if (it != vec.end())
        vec.erase(it);
}

BaseLink* BaseLinkContainer::getLink(const std::string & name) {
    if (auto l = getObjectFromName(name,m_input_links)) return static_cast<BaseLink*>(l);
    if (auto l = getObjectFromName(name,m_output_links)) return static_cast<BaseLink*>(l);
    if (auto l = getObjectFromName(name,m_inout_links)) return static_cast<BaseLink*>(l);
    if (auto l = getObjectFromName(name,m_list_input)) return static_cast<BaseLink*>(l);
    if (auto l = getObjectFromName(name,m_list_output)) return static_cast<BaseLink*>(l);
    return NULL;
}

BaseDataIn* BaseLinkContainer::findDataIn(const std::string & name) {
    return getObjectFromName(name,m_data_in);
}

BaseDataOut* BaseLinkContainer::findDataOut(const std::string & name) {
    return getObjectFromName(name,m_data_out);
}

Iterable<BaseLink> BaseLinkContainer::BaseLinkContainer::getLinks() const {
    auto res = core::makeMultiIterable<BaseLink>();
    res.addContainer(m_input_links);
    res.addContainer(m_output_links);
    res.addContainer(m_inout_links);
    res.addContainer(m_list_input);
    res.addContainer(m_list_output);
    return res;
}

void BaseLinkContainer::registerDataIn(BaseDataIn* d) { doRegister(m_data_in, d); }
void BaseLinkContainer::unregisterDataIn(BaseDataIn* d) { doUnregister(m_data_in, d); }

void BaseLinkContainer::registerDataOut(BaseDataOut* d) { doRegister(m_data_out, d); }
void BaseLinkContainer::unregisterDataOut(BaseDataOut* d) { doUnregister(m_data_out, d); }

void BaseLinkContainer::registerInputLink(BaseDataLinkIn* d) { doRegister(m_input_links, d); }
void BaseLinkContainer::unregisterInputLink(BaseDataLinkIn* d) { doUnregister(m_input_links, d); }

void BaseLinkContainer::registerOutputLink(BaseDataLinkOut* d) { doRegister(m_output_links, d); }
void BaseLinkContainer::unregisterOutputLink(BaseDataLinkOut* d) { doUnregister(m_output_links, d); }

void BaseLinkContainer::registerInOutputLink(BaseDataLinkInOut* d) { doRegister(m_inout_links, d); }
void BaseLinkContainer::unregisterInOutputLink(BaseDataLinkInOut* d) { doUnregister(m_inout_links, d); }

void BaseLinkContainer::registerListInput(BaseDataListInput* d) { doRegister(m_list_input, d); }
void BaseLinkContainer::unregisterListInput(BaseDataListInput* d) { doUnregister(m_list_input, d); }

void BaseLinkContainer::registerListOutput(BaseDataListOutput* d) { doRegister(m_list_output, d); }
void BaseLinkContainer::unregisterListOutput(BaseDataListOutput* d) { doUnregister(m_list_output, d); }


BaseSignalOut* BaseLocalTask::getOutputSignal(const std::string & name) {
    return getObjectFromName(name,m_signals_out);
}

void BaseLocalTask::registerSignalOut(BaseSignalOut* d) { doRegister(m_signals_out, d); }
void BaseLocalTask::unregisterSignalOut(BaseSignalOut* d) { doUnregister(m_signals_out, d); }

bool BaseConnectable::canExportInputToContext(BaseNodeContext * target, std::stringstream* err) const {
    if (!isInputConnectable()) {
        if (err) *err << "Export input failed.";
        return false;
    }

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) {
        if (err) *err << "Export input failed: invalid container context.";
        return false;
    }

    return ctx->canExportInputFrom(this, target,err);
}

bool BaseConnectable::canExportOutputToContext(BaseNodeContext * target, std::stringstream* err) const {
    if (!isOutputConnectable()) {
        if (err) *err << "Export output failed.";
        return false;
    }

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) {
        if (err) *err << "Export input failed: invalid container context.";
        return false;
    }

    return ctx->canExportOutputFrom(this, target,err);
}

InputProxy * BaseConnectable::exportInputToContext(BaseNodeContext * target, std::string name, bool existingConnection) {
    if (!isInputConnectable()) return NULL;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return NULL;

    if (! ctx->exportInputFrom(this, target, name, existingConnection)) return NULL;

    return target->findExportedAsInput(this);
}

OutputProxy * BaseConnectable::exportOutputToContext(BaseNodeContext * target, std::string name, bool existingConnection) {
    if (!isOutputConnectable()) return NULL;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return NULL;

    if (! ctx->exportOutputFrom(this, target, name, existingConnection)) return NULL;

    return target->findExportedAsOutput(this);
}

InputProxy* BaseConnectable::exportInput(std::string name) {
    if (!isInputConnectable()) return NULL;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return NULL;

    if (! ctx->exportInputFrom(this, ctx, name)) return NULL;

    return ctx->findExportedAsInput(this);
}

OutputProxy* BaseConnectable::exportOutput(std::string name) {
    if (!isOutputConnectable()) return NULL;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return NULL;

    if (! ctx->exportOutputFrom(this, ctx, name)) return NULL;

    return ctx->findExportedAsOutput(this);
}

void BaseConnectable::notifyConnectionStateChanged(BaseConnectable* other) {
    // A SOFA-owned Data can belong directly to a context or to a SOFA child
    // whose container is that context. Notify both endpoints after mutation,
    // not during path validation (when the connection does not yet exist).
    const auto notify = [](BaseConnectable* endpoint) {
        if (!endpoint) return;
        auto* owner = endpoint->getConnectableOwner();
        if (!owner) return;
        auto* direct = dynamic_cast<BaseNodeContext*>(owner);
        if (direct) direct->onConnectionStateChanged(endpoint);
        for (auto* context = owner->getContainerContext(); context;
             context = context->getParent()) {
            auto* node = dynamic_cast<BaseNodeContext*>(context);
            if (node && node != direct) node->onConnectionStateChanged(endpoint);
        }
    };
    notify(this);
    if (other != this) notify(other);
}

void BaseConnectable::unExportInput(BaseNodeContext * ctx) {
    if (!ctx) return;
    ctx->unExportInput(this);
}

void BaseConnectable::unExportOutput(BaseNodeContext * ctx) {
    if (!ctx) return;
    ctx->unExportOutput(this);
}

void BaseConnectable::validate_input_path(BaseConnectable* src, bool existingConnection) {
    auto dstCtx = getConnectableOwner()->getContainerContext();
    auto srcCtx = src->getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx) return;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca) return ;

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx) && dstCtx != lca)
        this->exportInputToContext(dynamic_cast<BaseNodeContext*>(dstCtx), "", existingConnection);

    if (!isRoot(srcCtx)  && srcCtx != lca)
        src->exportOutputToContext(dynamic_cast<BaseNodeContext*>(srcCtx), "", existingConnection);
}

void BaseConnectable::validate_output_path(BaseConnectable* dst, bool existingConnection) {
    auto dstCtx = dst->getConnectableOwner()->getContainerContext();
    auto srcCtx = getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx) return ;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca) return ;

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx) && dstCtx != lca)
        dst->exportInputToContext(dynamic_cast<BaseNodeContext*>(dstCtx), "", existingConnection);

    if (!isRoot(srcCtx) && srcCtx != lca)
        this->exportOutputToContext(dynamic_cast<BaseNodeContext*>(srcCtx), "", existingConnection);
}

bool BaseConnectable::can_validate_input_path(BaseConnectable *src, std::stringstream *err) const {
    if (!isInputConnectable()) {
        if (err) *err << "Export input failed: cannot validate input path.";
        return false;
    }
    if (!src->isOutputConnectable()) {
        if (err) *err << "Export output failed: cannot validate output path.";
        return false;
    }

    auto dstCtx = src->getConnectableOwner()->getContainerContext();
    auto srcCtx = getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx) return true;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca) {
        if (err) *err << "Input path validation failed: no common context ancestor.";
        return false;
    }

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx) && dstCtx != lca) {
        auto nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
        if (!nodeDst) {
            if (err) *err << "Input path validation failed: invalid destination context.";
            return false;
        }

        if (!src->canExportOutputToContext(nodeDst, err)) {
            if(err) *err << "Cannot export output.";
            return false;
        }
    }

    if (!isRoot(srcCtx) && srcCtx != lca) {
        auto nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
        if (!nodeSrc) {
            if (err) *err << "Input path validation failed: invalid source context.";
            return false;
        }

        if (!this->canExportInputToContext(nodeSrc, err)) {
            if(err) *err << "Cannot export input.";
            return false;
        }
    }

    return true;
}

bool BaseConnectable::can_validate_output_path(BaseConnectable *dst, std::stringstream *err) const {
    if (!isOutputConnectable()) {
        if (err) *err << "Export output failed: cannot validate output path.";
        return false;
    }

    if (!dst->isInputConnectable()) {
        if (err) *err << "Export input failed: cannot validate input path.";
        return false;
    }

    auto dstCtx = dst->getConnectableOwner()->getContainerContext();
    auto srcCtx = getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx) return true;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca) {
        if (err) *err << "Output path validation failed: no common context ancestor.";
        return false;
    }

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx) && dstCtx != lca) {
        auto nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
        if (!nodeDst) {
            if (err) *err << "Output path validation failed: invalid destination context.";
            return false;
        }

        if (!dst->canExportInputToContext(nodeDst, err)) {
            if(err) *err << "Cannot export input.";
            return false;
        }
    }

    if (!isRoot(srcCtx) && srcCtx != lca) {
        auto nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
        if (!nodeSrc) {
            if (err) *err << "Output path validation failed: invalid source context.";
            return false;
        }

        if (!this->canExportOutputToContext(nodeSrc, err)) {
            if(err) *err << "Cannot export output.";
            return false;
        }
    }

    return true;
}

}
