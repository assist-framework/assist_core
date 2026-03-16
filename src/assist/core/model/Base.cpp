#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

void ContainerContext::moveNode(std::shared_ptr<BaseNode> sptr) {
    if (! sptr) return;
    if (sptr->m_context == this) return;

    struct Connection {
        BaseConnectable* a;
        BaseConnectable* b;
    };

    ContainerContext* old_ctx = sptr->m_context;
    std::vector<Connection> connections;
    auto root = Context::getRootContext();

    //If new context == NULL we simply need to delete the sptr if it exists and cleanup proxies
    //----------------------------------
    // 1) collect connections BEFORE moving node
    //----------------------------------

    if (old_ctx) {
        for (auto n : root->getAllNodes()) {
            if (n == sptr.get()) continue;

            for (auto c1 : sptr->getConnectable()) {
                for (auto c2 : n->getConnectable()) {
                    if (c1->isConnectedTo(c2)) connections.push_back({c1, c2});
                    else if (c2->isConnectedTo(c1)) connections.push_back({c1, c2});
                }
            }
        }
    }

    //----------------------------------
    // 2) check if node can be moved
    //----------------------------------
    sptr->m_context = this; // temp affect the context to check if pin can be exported !
    for (const Connection & conn : connections) {
        bool valid = conn.a->can_validate_input_path(conn.b) ||
                     conn.a->can_validate_output_path(conn.b) ||
                     conn.b->can_validate_input_path(conn.a) ||
                     conn.b->can_validate_output_path(conn.b);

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

        for (auto c : sptr->getConnectable()) {
            c->unExportInput();
            c->unExportOutput();
        }

        old_ctx->delNodeSPtr(sptr);
    }

    //----------------------------------
    // 4) attach node to new context
    //----------------------------------
    sptr->m_context = this;
    storeNodeSPtr(sptr);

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

void BaseConnectable::unExportInput() {
    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (ctx) ctx->unExportInput(this);
}

void BaseConnectable::unExportOutput() {
    auto ctx = dynamic_cast<BaseNodeContext*>(getConnectableOwner()->getContainerContext());
    if (ctx) ctx->unExportOutput(this);
}

// InputProxy* BaseConnectable::getProxyInputInContext(BaseNodeContext* target) const {

//     if (!target)
//         return nullptr;

//     ContainerContext* ctx = getConnectableOwner()->getContainerContext();

//     while (ctx && ctx != target) {

//         auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
//         if (!node_ctx)
//             break;

//         auto proxy = node_ctx->isExportedAsInput(const_cast<BaseConnectable*>(this));
//         if (proxy)
//             return proxy;

//         ctx = ctx->getParent();
//     }

//     if (ctx == target) {
//         auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
//         if (node_ctx)
//             return node_ctx->isExportedAsInput(const_cast<BaseConnectable*>(this));
//     }

//     return nullptr;
// }

// OutputProxy* BaseConnectable::getProxyOutputInContext(BaseNodeContext* target) const {

//     if (!target)
//         return nullptr;

//     ContainerContext* ctx = getConnectableOwner()->getContainerContext();

//     while (ctx && ctx != target) {

//         auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
//         if (!node_ctx)
//             break;

//         auto proxy = node_ctx->isExportedAsOutput(const_cast<BaseConnectable*>(this));
//         if (proxy)
//             return proxy;

//         ctx = ctx->getParent();
//     }

//     if (ctx == target) {
//         auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
//         if (node_ctx)
//             return node_ctx->isExportedAsOutput(const_cast<BaseConnectable*>(this));
//     }

//     return nullptr;
// }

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
