#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

template<class T>
inline T* getObjectFromName(std::string name,const std::vector<T* > & ctx) {
    for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return NULL;
}


template<class T>
inline T* getObjectFromName(std::string name,const std::set<T* > & ctx) {
    for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return NULL;
}

template <typename VEC, typename T>
void doRegister(VEC& vec, T* d) {
    auto it = std::find(vec.begin(), vec.end(), d);
    if (it == vec.end()) {
        vec.push_back(d);
    }
}

template <typename VEC, typename T>
void doUnregister(VEC& vec, T* d) {
    auto it = std::find(vec.begin(), vec.end(), d);
    if (it != vec.end()) {
        vec.erase(it);
    }
}

BaseLink* BaseLinkContainer::getLink(const std::string & name) {
    // return getObjectFromName(name,m_links_input);
    return dynamic_cast<BaseLink*>(getObjectFromName(name,m_links));
}

BaseDataOut* BaseLinkContainer::getDataOut(const std::string & name) {
    return getObjectFromName(name,m_data_out);
}

// wrappers
void BaseLinkContainer::registerDataOut(BaseDataOut* d)         { doRegister(m_data_out, d); }
void BaseLinkContainer::unregisterDataOut(BaseDataOut* d)       { doUnregister(m_data_out, d); }

void BaseLinkContainer::registerLink(BaseLink* d)       { doRegister(m_links, d); }
void BaseLinkContainer::unregisterLink(BaseLink* d)       { doRegister(m_links, d); }

BaseSignalOut* BaseLocalTask::getOutputSignal(const std::string & name) {
    return getObjectFromName(name,m_signals_out);
}

void BaseLocalTask::registerSignalOut(BaseSignalOut* d)     { doRegister(m_signals_out, d); }

void BaseLocalTask::unregisterSignalOut(BaseSignalOut* d)   { doUnregister(m_signals_out, d); }



bool BaseConnectable::canExportInputToContext(BaseNodeContext * c)
{
    if (!c) return false;

    if (!canExportInput())
        return false;

    auto ctx =
        getConnectableOwner()->getContainerContext();

    if (!ctx)
        return false;

    // export uniquement dans un ancêtre
    if (!ctx->isParent(c))
        return false;

    // déjà exporté ?
    if (c->isExportedAsInput(this))
        return false;

    return true;
}

bool BaseConnectable::canExportOutputToContext(BaseNodeContext * c)
{
    if (!c) return false;

    if (!canExportOutput())
        return false;

    auto ctx =
        getConnectableOwner()->getContainerContext();

    if (!ctx)
        return false;

    if (!ctx->isParent(c))
        return false;

    if (c->isExportedAsOutput(this))
        return false;

    return true;
}

InputProxy * BaseConnectable::exportInput(BaseNodeContext * c, std::string name)
{
    if (canExportInputToContext(c))
        return c->exportInput(this, name);

    return nullptr;
}

OutputProxy * BaseConnectable::exportOutput(BaseNodeContext * c, std::string name)
{
    if (canExportOutputToContext(c))
        return c->exportOutput(this, name);

    return nullptr;
}

bool BaseConnectable::canUnExportInputToContext(BaseNodeContext * c)
{
    if (!c) return false;

    auto p = c->isExportedAsInput(this);
    if (!p)
        return false;

    if (isConnectedThrough(p))
        return false;

    return true;
}

bool BaseConnectable::canUnExportOutputToContext(BaseNodeContext * c)
{
    if (!c) return false;

    auto p = c->isExportedAsOutput(this);
    if (!p)
        return false;

    if (isConnectedThrough(p))
        return false;

    return true;
}

void BaseConnectable::unExportInput(BaseNodeContext * c)
{
    if (!canUnExportInputToContext(c))
        return;

    c->unExportInput(this);
}

void BaseConnectable::unExportOutput(BaseNodeContext * c)
{
    if (!canUnExportOutputToContext(c))
        return;

    c->unExportOutput(this);
}

bool BaseConnectable::isConnectedThrough(InputProxy * p)
{
    if (!p) return false;

    auto root = Context::getRootContext();

    for (auto node : root->getAllNodes())
    {
        for (auto c : node->getConnectable())
        {
            if (c == this)
                continue;

            if (c->isConnectedTo(this))
            {
                auto lca = ContainerContext::findLCA(
                    c->getConnectableOwner()->getContainerContext(),
                    getConnectableOwner()->getContainerContext()
                );

                if (lca == p->getNodeContext())
                    return true;
            }
        }
    }

    return false;
}

bool BaseConnectable::isConnectedThrough(OutputProxy * p)
{
    if (!p) return false;

    auto root = Context::getRootContext();

    for (auto node : root->getAllNodes())
    {
        for (auto c : node->getConnectable())
        {
            if (c == this)
                continue;

            if (this->isConnectedTo(c))
            {
                auto lca = ContainerContext::findLCA(
                    c->getConnectableOwner()->getContainerContext(),
                    getConnectableOwner()->getContainerContext()
                );

                if (lca == p->getNodeContext())
                    return true;
            }
        }
    }

    return false;
}

InputProxy* BaseConnectable::getProxyInputInContext(BaseNodeContext* target) const {
    if (!target) return nullptr;

    // remonter dans la hiérarchie pour trouver le connectable owner
    ContainerContext* ctx = getConnectableOwner()->getContainerContext();

    while (ctx && ctx != target) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!node_ctx) break;

        InputProxy* proxy = node_ctx->isExportedAsInput(const_cast<BaseConnectable*>(this));
        if (proxy) return proxy;

        ctx = ctx->getParent();
    }

    // si ctx == target, on vérifie ce contexte
    if (ctx == target) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (node_ctx)
            return node_ctx->isExportedAsInput(const_cast<BaseConnectable*>(this));
    }

    return nullptr;
}

OutputProxy* BaseConnectable::getProxyOutputInContext(BaseNodeContext* target) const {
    if (!target) return nullptr;

    ContainerContext* ctx = getConnectableOwner()->getContainerContext();

    while (ctx && ctx != target) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (!node_ctx) break;

        OutputProxy* proxy = node_ctx->isExportedAsOutput(const_cast<BaseConnectable*>(this));
        if (proxy) return proxy;

        ctx = ctx->getParent();
    }

    if (ctx == target) {
        auto node_ctx = dynamic_cast<BaseNodeContext*>(ctx);
        if (node_ctx)
            return node_ctx->isExportedAsOutput(const_cast<BaseConnectable*>(this));
    }

    return nullptr;
}

bool BaseConnectable::validate_input_path(BaseConnectable * src) {
    auto dstCtx = getConnectableOwner()->getContainerContext();
    auto srcCtx = src->getConnectableOwner()->getContainerContext();

    if (srcCtx == dstCtx) return true;

    ContainerContext* lca = ContainerContext::findLCA(srcCtx, dstCtx);

    if (!lca) return false;

    InputProxy* a = BaseNodeContext::resolveUpInput(this, lca);
    OutputProxy* b = BaseNodeContext::resolveUpOutput(src, lca);

    bool a_ok = (bool)a || dstCtx == lca; // when this or dst is in the root context, resoluveUpIn/Output returns a nullptr (since no proxy exists) 
    bool b_ok = (bool)b || srcCtx == lca; // testing if their context is equal to the lca (thus the root Context) resolve this issue
    return a_ok && b_ok;
}

bool BaseConnectable::validate_output_path(BaseConnectable * dst) {
    auto dstCtx = dst->getConnectableOwner()->getContainerContext();
    auto srcCtx = getConnectableOwner()->getContainerContext();

    if (srcCtx == dstCtx) return true;

    ContainerContext* lca = ContainerContext::findLCA(srcCtx, dstCtx);

    if (!lca) return false;

    InputProxy* a = BaseNodeContext::resolveUpInput(dst, lca);
    OutputProxy* b = BaseNodeContext::resolveUpOutput(this, lca);

    bool a_ok = (bool)a || dstCtx == lca; // when this or dst is in the root context, resoluveUpIn/Output returns a nullptr (since no proxy exists) 
    bool b_ok = (bool)b || srcCtx == lca; // testing if their context is equal to the lca (thus the root Context) resolve this issue
    return a_ok && b_ok;
}

}
