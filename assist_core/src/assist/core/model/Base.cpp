#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {



void ContainerContext::moveNodes(const std::vector<std::shared_ptr<BaseNode>>& nodes) {
    if (nodes.empty()) return;

    //----------------------------------
    // 0) OLD CONTEXTS + VALID INPUT
    //----------------------------------
    std::unordered_map<BaseNode*, ContainerContext*> old_contexts;

    for (auto& n : nodes) {
        if (!n) continue;
        old_contexts[n.get()] = n->m_context;
    }

    // A typed context is a structural boundary, not merely a creation-menu
    // filter.  Reject the complete batch before touching links or ownership.
    for (const auto& n : nodes) {
        // Data nodes and constructor-owned task helpers are implementation
        // details, not scene components selected from a context factory. New
        // scene nodes are already checked by ObjectFactory::create(context).
        // This second guard therefore applies only to actual reparenting of an
        // existing task/component.
        if (n && n->m_context && !n->isComponentOwned() &&
            !dynamic_cast<BaseDataNode*>(n.get()) &&
            !ObjectFactory::allows(n.get(), this)) {
            std::cerr << "Cannot move node '" << n->getName()
                      << "' to context '" << getName()
                      << "': its component type is not accepted by this context.\n";
            return;
        }
    }

    //----------------------------------
    // 0.1) MOVING PREDICATE (IMPORTANT: uses isChild)
    //----------------------------------
    auto isMoving = [&](BaseConnectableOwner* owner) -> bool {
        for (auto& n : nodes) {
            if (n && n->isChild(owner))
                return true;
        }
        return false;
    };

    //----------------------------------
    // 1) COLLECT EXTERNAL CONNECTIONS ONLY
    //----------------------------------
    struct ExternalConnection { Connection connection; bool firstMoving; };
    std::vector<ExternalConnection> external_connections;

    for (auto conn : core::RootContext::getRootContext()->getAllConnections()) {
        auto* a = conn->first->getConnectableOwner();
        auto* b = conn->second->getConnectableOwner();

        // std::cout << a->getName() << "(" << a->getContainerContext() << ") <-> " << b->getName() << "(" << b->getContainerContext() << ")" << std::endl;

        bool aMoving = isMoving(a);
        bool bMoving = isMoving(b);

        // if(doo) {
            // std::cout << a->getName() << "." << conn->first->getName() << " " << (aMoving ? "move" : "fix")
                  // << " -> " << b->getName() << "." << conn->second->getName() << " " << (bMoving ? "move" : "fix") << std::endl;
        // }

        // internal batch connection → ignore completely
        if (aMoving && bMoving)
            continue;

        // only connections touching the batch
        if (aMoving || bMoving)
            external_connections.push_back({*conn, aMoving});
    }

    //----------------------------------
    // 3) VALIDATION (GLOBAL, NO SIDE EFFECTS)
    //----------------------------------
    for (const auto& external : external_connections) {
        const auto& conn = external.connection;
        std::stringstream err1, err2;
        bool valid =
            conn.first->can_validate_input_path(conn.second, &err1) ||
            conn.second->can_validate_input_path(conn.first, &err1) ||
            conn.first->can_validate_output_path(conn.second, &err2) ||
            conn.second->can_validate_output_path(conn.first, &err2);

        if (!valid) {
            // rollback
            for (auto& n : nodes) {
                n->m_context = old_contexts[n.get()];
            }

            std::cerr << "Cannot move node(s) : ";
            if(!err1.str().empty()) std::cerr << err1.str() << " ";
            if(!err2.str().empty()) std::cerr << err2.str() << "\n";
            return;
        }
        
    }

    //----------------------------------
    // 5) MOVE NODES
    //----------------------------------
    for (auto& n : nodes) {

        auto old_ctx = old_contexts[n.get()];

        if (old_ctx) {
            old_ctx->delNodeSPtr(n);
        }

        n->m_context = this;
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

    //----------------------------------
    // 6) REBUILD PROXIES (FINAL STATE ONLY)
    //----------------------------------
    for (const auto& external : external_connections) {
        const auto& conn = external.connection;
        if (external.firstMoving) {
            // std::cout << "CONNECTION MOVING" << conn.first->getName() << " <=> " << conn.second->getName() << std::endl;

            if (conn.first->can_validate_input_path(conn.second))
                conn.first->validate_input_path(conn.second);
            else if(conn.second->can_validate_input_path(conn.first)) // important for link out
                conn.second->validate_input_path(conn.first);
            else if (conn.first->isInputConnectable() && conn.second->isOutputConnectable())
                conn.first->validate_input_path(conn.second, true);
            else if (conn.second->isInputConnectable() && conn.first->isOutputConnectable())
                conn.second->validate_input_path(conn.first, true);
        } else {
            // std::cout << "CONNECTION MOVING" << conn.first->getName() << " <=> " << conn.second->getName() << std::endl;

            if (conn.second->can_validate_output_path(conn.first))
                conn.second->validate_output_path(conn.first);
            else if(conn.first->can_validate_output_path(conn.second)) // important for link out
                conn.first->validate_output_path(conn.second);
            else if (conn.second->isOutputConnectable() && conn.first->isInputConnectable())
                conn.second->validate_output_path(conn.first, true);
            else if (conn.first->isOutputConnectable() && conn.second->isInputConnectable())
                conn.first->validate_output_path(conn.second, true);
        }
    }

}

void ContainerContext::moveNodes(const std::vector<BaseNode *>& nodes) {
    std::vector<std::shared_ptr<BaseNode> > nodes_to_move;
    for (unsigned i=0;i<nodes.size();i++) {
        if (auto s = nodes[i]->getNodeSptr()) {
            nodes_to_move.push_back(s);
        }
    }
    moveNodes(nodes_to_move);
}


void ContainerContext::moveNode(std::shared_ptr<BaseNode> n) {
    std::vector<std::shared_ptr<BaseNode> > nodes_to_move;
    nodes_to_move.push_back(n);
    moveNodes(nodes_to_move);
}

void ContainerContext::moveNode(BaseNode * n) {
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
