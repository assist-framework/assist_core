#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

static bool nodeBelongsToSubtree(BaseConnectableOwner* node, BaseNode* root) {
    if (!node || !root) return false;

    auto ctx = node->getContainerContext();
    auto rootCtx = root->getContainerContext();

    while (ctx) {
        if (ctx == rootCtx) return true;
        ctx = ctx->getParent();
    }

    return false;
}

void ContainerContext::moveNode(std::shared_ptr<BaseNode> sptr) {
    if (! sptr) return;
    if (sptr->m_context == this) return;

    ContainerContext* old_ctx = sptr->m_context;

    std::vector<Connection> connections;
    auto root = Context::getRootContext();

    //If new context == NULL we simply need to delete the sptr if it exists and cleanup proxies
    //----------------------------------
    // 1) collect connections BEFORE moving node
    //----------------------------------

    if (old_ctx) {
        for (auto n : root->getNodes()) {
            for (auto c : n->getConnections()) {
                // if (c->first->getConnectableOwner() == sptr.get() || c->second->getConnectableOwner() == sptr.get())
                connections.push_back(*c);
            }
        }
    }

    std::cout << "FOUND : " << connections.size() << " connections " << std::endl;

    //----------------------------------
    // 2) check all the connections in the graph to make sure the node can be moved
    //----------------------------------
    sptr->m_context = this; // temp affect the context to check if pin can be exported !
    for (const Connection & conn : connections) {
        bool valid = conn.first->can_validate_input_path(conn.second) ||
                     conn.first->can_validate_output_path(conn.second) ||
                     conn.second->can_validate_input_path(conn.first) ||
                     conn.second->can_validate_output_path(conn.first);

        if (! valid) {
            sptr->m_context = old_ctx; // temp affect the context to check if pin can be exported !
            std::cerr << "Cannot move node, proxy export blocked" << std::endl;
            return;
        }
    }

    //----------------------------------
    // 3) remove node from old context (cleanup proxies)
    //----------------------------------
    if (old_ctx) {
        sptr->m_context = old_ctx; // reaffect old context so that we can cleanup

        if (auto old_node_ctx = dynamic_cast<BaseNodeContext*>(old_ctx)) {
            while (old_node_ctx) {
                std::unordered_set<core::BaseConnectable*> in_to_delete;
                std::unordered_set<core::BaseConnectable*> out_to_delete;

                //First collect since we will delete them
                for (auto prox : old_node_ctx->inputProxies()) {
                    if (nodeBelongsToSubtree(prox->getConnectable()->getConnectableOwner(), sptr.get()))
                        in_to_delete.insert(prox->getConnectable());
                }

                for (auto prox : old_node_ctx->outputProxies()) {
                    if (nodeBelongsToSubtree(prox->getConnectable()->getConnectableOwner(), sptr.get()))
                        out_to_delete.insert(prox->getConnectable());
                }

                for (auto c : in_to_delete)
                    old_node_ctx->local_unExportInput(c);

                for (auto c : out_to_delete)
                    old_node_ctx->local_unExportOutput(c);

                old_node_ctx = dynamic_cast<BaseNodeContext*>(old_node_ctx->getParent());
            }
        }

        old_ctx->delNodeSPtr(sptr);
    }

    //----------------------------------
    // 4) attach node to new context
    //----------------------------------
    sptr->m_context = this;
    storeNodeSPtr(sptr);

    //----------------------------------
    // 5) export proxies for all connections of the moved node
    //----------------------------------
    for (auto& conn : connections) {
        if (conn.first->getConnectableOwner() == sptr.get() || conn.second->getConnectableOwner() == sptr.get()) {
            if (conn.first->can_validate_input_path(conn.second)) conn.first->validate_input_path(conn.second);
            else if (conn.first->can_validate_output_path(conn.second)) conn.first->validate_output_path(conn.second);
            else if (conn.second->can_validate_input_path(conn.first)) conn.second->validate_input_path(conn.first);
            else if (conn.second->can_validate_output_path(conn.first)) conn.second->validate_output_path(conn.first);
        }
    }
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
    return dynamic_cast<BaseLink*>(getObjectFromName(name,m_links));
}

BaseDataOut* BaseLinkContainer::getDataOut(const std::string & name) {
    return getObjectFromName(name,m_data_out);
}

void BaseLinkContainer::registerDataOut(BaseDataOut* d) { doRegister(m_data_out, d); }
void BaseLinkContainer::unregisterDataOut(BaseDataOut* d) { doUnregister(m_data_out, d); }

void BaseLinkContainer::registerLink(BaseLink* d) { doRegister(m_links, d); }
void BaseLinkContainer::unregisterLink(BaseLink* d) { doUnregister(m_links, d); }

BaseSignalOut* BaseLocalTask::getOutputSignal(const std::string & name) {
    return getObjectFromName(name,m_signals_out);
}

void BaseLocalTask::registerSignalOut(BaseSignalOut* d) { doRegister(m_signals_out, d); }
void BaseLocalTask::unregisterSignalOut(BaseSignalOut* d) { doUnregister(m_signals_out, d); }

bool BaseConnectable::canExportInputToContext(BaseNodeContext * target) const {

    if (!canExportInput()) return false;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return false;

    return ctx->canExportInputFrom(this, target);
}

bool BaseConnectable::canExportOutputToContext(BaseNodeContext * target) const {

    if (!canExportOutput())
        return false;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx)
        return false;

    return ctx->canExportOutputFrom(this, target);
}

bool BaseConnectable::exportInput(BaseNodeContext * target, std::string name) {

    if (!canExportInput()) return false;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return false;

    return ctx->exportInputFrom(this, target, name);
}

bool BaseConnectable::exportOutput(BaseNodeContext * target, std::string name) {

    if (!canExportOutput()) return false;

    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (!ctx) return false;

    return ctx->exportOutputFrom(this, target, name);
}

static bool connectionPassesThroughContext(BaseConnectable* src, BaseConnectable* dst, BaseNodeContext* ctx) {
    auto srcCtx = src->getConnectableOwner()->getContainerContext();
    auto dstCtx = dst->getConnectableOwner()->getContainerContext();

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca) return false;

    srcCtx = childUnderLCA(srcCtx, lca);
    dstCtx = childUnderLCA(dstCtx, lca);

    // si le contexte actuel est sur le chemin entre srcCtx et lca ou dstCtx et lca
    BaseNodeContext* nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
    while (nodeSrc) {
        if (nodeSrc == ctx) return true;
        nodeSrc = dynamic_cast<BaseNodeContext*>(nodeSrc->getParent());
    }

    BaseNodeContext* nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
    while (nodeDst) {
        if (nodeDst == ctx) return true;
        nodeDst = dynamic_cast<BaseNodeContext*>(nodeDst->getParent());
    }

    return false;
}

void BaseConnectable::unExportInput(BaseNodeContext * ctx) {
    if (!ctx) return;

    // 1) Collecte des contextes non supprimables
    std::unordered_set<BaseNodeContext*> keepContexts;
    for (auto n : Context::getRootContext()->getNodes()) {
        for (auto c : n->getConnections()) {
            if (c->first != this && c->second != this) continue;

            BaseConnectable* other = (c->first == this) ? c->second : c->first;

            auto srcCtx = this->getConnectableOwner()->getContainerContext();
            auto dstCtx = other->getConnectableOwner()->getContainerContext();
            auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
            if (!lca) continue;

            // chemins vers LCA
            BaseNodeContext* nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
            while (nodeSrc && nodeSrc != lca) {
                keepContexts.insert(nodeSrc);
                nodeSrc = dynamic_cast<BaseNodeContext*>(nodeSrc->getParent());
            }

            BaseNodeContext* nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
            while (nodeDst && nodeDst != lca) {
                keepContexts.insert(nodeDst);
                nodeDst = dynamic_cast<BaseNodeContext*>(nodeDst->getParent());
            }
        }
    }

    std::cout << "FOUND : " << keepContexts.size() << " context crossed by connection " << std::endl;

    // 2) Remonter et supprimer les proxies tant que le contexte n'est pas dans keepContexts
    BaseNodeContext* current = ctx;
    while (current) {
        if (keepContexts.find(current) == keepContexts.end()) {
            current->local_unExportInput(this);
            current = dynamic_cast<BaseNodeContext*>(current->getParent());
        } else {
            break; // s'arrête dès qu'on trouve un contexte encore utilisé
        }
    }
}

void BaseConnectable::unExportOutput(BaseNodeContext * ctx) {
    if (!ctx) return;

    // 1) Collecte des contextes non supprimables
    std::unordered_set<BaseNodeContext*> keepContexts;
    for (auto n : Context::getRootContext()->getNodes()) {
        for (auto c : n->getConnections()) {
            if (c->first != this && c->second != this) continue;

            BaseConnectable* other = (c->first == this) ? c->second : c->first;

            auto srcCtx = this->getConnectableOwner()->getContainerContext();
            auto dstCtx = other->getConnectableOwner()->getContainerContext();
            auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
            if (!lca) continue;

            // chemins vers LCA
            BaseNodeContext* nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
            while (nodeSrc && nodeSrc != lca) {
                keepContexts.insert(nodeSrc);
                nodeSrc = dynamic_cast<BaseNodeContext*>(nodeSrc->getParent());
            }

            BaseNodeContext* nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
            while (nodeDst && nodeDst != lca) {
                keepContexts.insert(nodeDst);
                nodeDst = dynamic_cast<BaseNodeContext*>(nodeDst->getParent());
            }
        }
    }

    std::cout << "FOUND : " << keepContexts.size() << " context crossed by connection " << std::endl;

    // 2) Remonter et supprimer les proxies tant que le contexte n'est pas dans keepContexts
    BaseNodeContext* current = ctx;
    while (current) {
        if (keepContexts.find(current) == keepContexts.end()) {
            current->local_unExportOutput(this);
            current = dynamic_cast<BaseNodeContext*>(current->getParent());
        } else {
            break; // s'arrête dès qu'on trouve un contexte encore utilisé
        }
    }
}

void BaseConnectable::validate_input_path(BaseConnectable* src) {

    auto dstCtx = getConnectableOwner()->getContainerContext();
    auto srcCtx = src->getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx)
        return ;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca)
        return ;

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx)) {

        auto nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
        if (!nodeDst)
            return ;

        if (!this->exportInput(nodeDst))
            return ;
    }

    if (!isRoot(srcCtx)) {

        auto nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
        if (!nodeSrc)
            return ;

        if (!src->exportOutput(nodeSrc))
            return ;
    }
}

void BaseConnectable::validate_output_path(BaseConnectable* dst) {

    auto dstCtx = dst->getConnectableOwner()->getContainerContext();
    auto srcCtx = getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx)
        return ;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca)
        return ;

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx)) {

        auto nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
        if (!nodeDst)
            return ;

        if (!dst->exportInput(nodeDst))
            return ;
    }

    if (!isRoot(srcCtx)) {

        auto nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
        if (!nodeSrc)
            return ;

        if (!this->exportOutput(nodeSrc))
            return ;
    }
}

bool BaseConnectable::can_validate_input_path(BaseConnectable * src) const {
    if (! canExportInput())return false;
    if (! src->canExportOutput()) return false;

    auto dstCtx = src->getConnectableOwner()->getContainerContext();
    auto srcCtx = getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx)
        return true;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca)
        return false;

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx)) {

        auto nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
        if (!nodeDst)
            return false;

        if (!src->canExportOutputToContext(nodeDst))
            return false;
    }

    if (!isRoot(srcCtx)) {

        auto nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
        if (!nodeSrc)
            return false;

        if (!this->canExportInputToContext(nodeSrc))
            return false;
    }

    return true;
}

bool BaseConnectable::can_validate_output_path(BaseConnectable * dst) const {
    if (! canExportOutput()) return false;
    if (! dst->canExportInput()) return false;

    auto dstCtx = dst->getConnectableOwner()->getContainerContext();
    auto srcCtx = getConnectableOwner()->getContainerContext();

    if (dstCtx == srcCtx)
        return true;

    auto lca = ContainerContext::findLCA(srcCtx, dstCtx);
    if (!lca)
        return false;

    dstCtx = childUnderLCA(dstCtx, lca);
    srcCtx = childUnderLCA(srcCtx, lca);

    if (!isRoot(dstCtx)) {

        auto nodeDst = dynamic_cast<BaseNodeContext*>(dstCtx);
        if (!nodeDst)
            return false;

        if (!dst->canExportInputToContext(nodeDst))
            return false;
    }

    if (!isRoot(srcCtx)) {

        auto nodeSrc = dynamic_cast<BaseNodeContext*>(srcCtx);
        if (!nodeSrc)
            return false;

        if (!this->canExportOutputToContext(nodeSrc))
            return false;
    }

    return true;
}

}
