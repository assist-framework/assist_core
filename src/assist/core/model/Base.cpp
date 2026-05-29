#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

void ContainerContext::moveNodes(const std::vector<std::shared_ptr<BaseNode>>& nodes)
{
    if (nodes.empty()) return;

    //----------------------------------
    // 0) OLD CONTEXTS + VALID INPUT
    //----------------------------------
    std::unordered_map<BaseNode*, ContainerContext*> old_contexts;

    for (auto& n : nodes) {
        if (!n) continue;
        old_contexts[n.get()] = n->m_context;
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
    std::vector<Connection> external_connections;

    auto root = core::Context::getRootContext();

    for (auto* n : root->getNodes()) {
        for (auto conn : n->getConnections()) {
            auto* a = conn->first->getConnectableOwner();
            auto* b = conn->second->getConnectableOwner();
            
            bool aMoving = isMoving(a);
            bool bMoving = isMoving(b);

            // if(doo) {
            //     std::cout << a->getName() << "." << conn->first->getName() << " " << (aMoving ? "move" : "fix") 
            //     << " -> " << b->getName() << "." << conn->second->getName() << " " << (bMoving ? "move" : "fix") << "\n";
            // }

            // internal batch connection → ignore completely
            if (aMoving && bMoving)
                continue;

            // only connections touching the batch
            if (aMoving || bMoving)
                external_connections.push_back(*conn);
        }
    }

    //----------------------------------
    // 3) VALIDATION (GLOBAL, NO SIDE EFFECTS)
    //----------------------------------
    for (const auto& conn : external_connections) {
        std::stringstream err1, err2;
        bool valid =
            conn.first->can_validate_input_path(conn.second, &err1) ||
            conn.first->can_validate_output_path(conn.second, &err2);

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
    // 4) CLEANUP OLD PROXIES
    //----------------------------------
    for (auto& [node, old_ctx] : old_contexts) {

        if (!old_ctx) continue;

        if (auto old_node_ctx = dynamic_cast<BaseNodeContext*>(old_ctx)) {
            std::vector<InputProxy*> input_proxies; // it's important to copy in a tmp struct, since unExportInput can invalidate the proxy iterable
            for (auto p : old_node_ctx->inputProxies()) 
                input_proxies.push_back(p);

            std::vector<OutputProxy*> output_proxies;
            for (auto p : old_node_ctx->outputProxies())
                output_proxies.push_back(p);

            for (auto p : input_proxies) {
                if (isMoving(p->getConnectable()->getConnectableOwner())) {
                    old_node_ctx->unExportInput(p->getConnectable());
                }
            }

            for (auto p : output_proxies) {
                if (isMoving(p->getConnectable()->getConnectableOwner())) {
                    old_node_ctx->unExportOutput(p->getConnectable());
                }
            }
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
    }

    //----------------------------------
    // 6) REBUILD PROXIES (FINAL STATE ONLY)
    //----------------------------------
    for (const auto& conn : external_connections) {
        if (isMoving(conn.first->getConnectableOwner())) {
            if (conn.first->can_validate_input_path(conn.second))
                conn.first->validate_input_path(conn.second);
            else if(conn.second->can_validate_input_path(conn.first)) // important for link out
                conn.second->validate_input_path(conn.first);
        } else {
            if (conn.second->can_validate_output_path(conn.first))
                conn.second->validate_output_path(conn.first);
            else if(conn.first->can_validate_output_path(conn.second)) // important for link out
                conn.first->validate_output_path(conn.second);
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

// void ContainerContext::moveNode(std::shared_ptr<BaseNode> sptr) {
//     if (! sptr) return;
//     if (sptr->m_context == this) return;

//     ContainerContext* old_ctx = sptr->m_context;

//     std::vector<Connection> connections;
//     // auto root = Context::getRootContext();

//     //If new context == NULL we simply need to delete the sptr if it exists and cleanup proxies
//     //----------------------------------
//     // 1) collect connections BEFORE moving node
//     //----------------------------------

//     if (old_ctx) {
//         for (auto n : core::Context::getRootContext()->getNodes()) {
//             for (auto conn : n->getConnections()) {
//                 if (sptr->isChild(conn->first->getConnectableOwner()) || sptr->isChild(conn->second->getConnectableOwner())) {
//                     connections.push_back(*conn);
//                 }
//             }
//         }
//     }

// //    std::cout << "FOUND : " << connections.size() << " connections " << std::endl;

//     //----------------------------------
//     // 2) check all the connections in the graph to make sure the node can be moved
//     //----------------------------------
//     sptr->m_context = this; // temp affect the context to check if pin can be exported !
//     for (const Connection & conn : connections) {
//         bool valid = conn.first->can_validate_input_path(conn.second) ||
//                      conn.first->can_validate_output_path(conn.second);
//                     // ||
//                      // conn.second->can_validate_input_path(conn.first) ||
//                      // conn.second->can_validate_output_path(conn.first);

//         if (! valid) {
//             sptr->m_context = old_ctx; // temp affect the context to check if pin can be exported !
//             std::cerr << "Cannot move node, proxy export blocked" << std::endl;
//             return;
//         }
//     }

//     //----------------------------------
//     // 3) remove node from old context (cleanup proxies)
//     //----------------------------------
//     if (old_ctx) {
//         sptr->m_context = old_ctx; // reaffect old context so that we can cleanup

//         if (auto old_node_ctx = dynamic_cast<BaseNodeContext*>(old_ctx)) {

//             //Copy proxies since we may delete some of them
//             std::vector<InputProxy*> input_proxies;
//             for (auto p : old_node_ctx->inputProxies()) input_proxies.push_back(p);

//             std::vector<OutputProxy*> output_proxies;
//             for (auto p : old_node_ctx->outputProxies()) output_proxies.push_back(p);

//             for (auto p : input_proxies) {
//                 if (sptr->isChild(p->getConnectable()->getConnectableOwner())) {
//                     old_node_ctx->unExportInput(p->getConnectable());
//                 }
//             }
//             for (auto p : output_proxies) {
//                 if (sptr->isChild(p->getConnectable()->getConnectableOwner())) {
//                     old_node_ctx->unExportOutput(p->getConnectable());
//                 }
//             }
//         }

//         old_ctx->delNodeSPtr(sptr);
//     }

//     //----------------------------------
//     // 4) attach node to new context
//     //----------------------------------
//     sptr->m_context = this;
//     storeNodeSPtr(sptr);

//     //----------------------------------
//     // 5) export proxies for all connections of the moved node
//     //----------------------------------
//     for (auto& conn : connections) {
//         // if (sptr->isChild(conn.first->getConnectableOwner()) || sptr->isChild(conn.second->getConnectableOwner())) {
//             if (conn.first->can_validate_input_path(conn.second)) conn.first->validate_input_path(conn.second);
//             else if (conn.first->can_validate_output_path(conn.second)) conn.first->validate_output_path(conn.second);
//             // else if (conn.second->can_validate_input_path(conn.first)) conn.second->validate_input_path(conn.first);
//             // else if (conn.second->can_validate_output_path(conn.first)) conn.second->validate_output_path(conn.first);
//         // }
//     }
// }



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
    return NULL;
}

BaseDataOut* BaseLinkContainer::getDataOut(const std::string & name) {
    return getObjectFromName(name,m_data_out);
}

Iterable<BaseLink> BaseLinkContainer::BaseLinkContainer::getLinks() const {
    auto res = core::makeMultiIterable<BaseLink>();
    res.addContainer(m_input_links);
    res.addContainer(m_output_links);
    res.addContainer(m_inout_links);
    res.addContainer(m_list_input);
    return res;
}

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

InputProxy * BaseConnectable::exportInputToContext(BaseNodeContext * target, std::string name) {
    if (!isInputConnectable()) return NULL;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return NULL;

    if (! ctx->exportInputFrom(this, target, name)) return NULL;

    return target->findExportedAsInput(this);
}

OutputProxy * BaseConnectable::exportOutputToContext(BaseNodeContext * target, std::string name) {
    if (!isOutputConnectable()) return NULL;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return NULL;

    if (! ctx->exportOutputFrom(this, target, name)) return NULL;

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

void BaseConnectable::unExportInput(BaseNodeContext * ctx) {
    if (!ctx) return;
    ctx->unExportInput(this);
}

void BaseConnectable::unExportOutput(BaseNodeContext * ctx) {
    if (!ctx) return;
    ctx->unExportOutput(this);
}

void BaseConnectable::validate_input_path(BaseConnectable* src) {
    auto dstCtx = getConnectableOwner()->getContainerContext();
    auto srcCtx = src->getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx) return;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca) return ;

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx) && dstCtx != lca)
        this->exportInputToContext(dynamic_cast<BaseNodeContext*>(dstCtx));

    if (!isRoot(srcCtx)  && srcCtx != lca)
        src->exportOutputToContext(dynamic_cast<BaseNodeContext*>(srcCtx));
}

void BaseConnectable::validate_output_path(BaseConnectable* dst) {
    auto dstCtx = dst->getConnectableOwner()->getContainerContext();
    auto srcCtx = getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx) return ;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca) return ;

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx) && dstCtx != lca)
        dst->exportInputToContext(dynamic_cast<BaseNodeContext*>(dstCtx));

    if (!isRoot(srcCtx) && srcCtx != lca)
        this->exportOutputToContext(dynamic_cast<BaseNodeContext*>(srcCtx));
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

        if (!src->canExportOutputToContext(nodeDst, err)) return false;
    }

    if (!isRoot(srcCtx) && srcCtx != lca) {
        auto nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
        if (!nodeSrc) {
            if (err) *err << "Input path validation failed: invalid source context.";
            return false;
        }

        if (!this->canExportInputToContext(nodeSrc, err)) return false;
    }

    return true;
}

bool BaseConnectable::can_validate_output_path(BaseConnectable *dst, std::stringstream *err) const {
    if (!isOutputConnectable()) {
        if (err) *err << "Export output failed: cannot validate output path.";
        return false;
    }

    if (!dst->isInputConnectable()) {
        if (err) *err << "Export input failed: cannot validate intput path.";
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

        if (!dst->canExportInputToContext(nodeDst, err)) return false;
    }

    if (!isRoot(srcCtx) && srcCtx != lca) {
        auto nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
        if (!nodeSrc) {
            if (err) *err << "Output path validation failed: invalid source context.";
            return false;
        }

        if (!this->canExportOutputToContext(nodeSrc, err)) return false;
    }

    return true;
}

}
