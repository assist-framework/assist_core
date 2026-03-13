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

// TODO : temporary virtual so Group automatically creates proxies when needed
BaseConnectable::InputProxy * BaseConnectable::isExportedAsInput(BaseNodeContext * ctx) {
    for(auto in : ctx->m_proxy_input) {
        if(in->getConnectable() == this) return in.get();
    }
    return nullptr;
}
BaseConnectable::InputProxy * BaseConnectable::exportInput(BaseNodeContext * ctx, std::string name) {
    if(auto * i = isExportedAsInput(ctx)) return i;

    std::shared_ptr<InputProxy> res;
    
    if(name.empty()) res = std::make_shared<InputProxy>(this,ctx);
    else res = std::make_shared<InputProxy>(this, ctx, name);

    ctx->m_proxy_input.insert(res);
    return res.get();
}

BaseConnectable::OutputProxy * BaseConnectable::isExportedAsOutput(BaseNodeContext * ctx) {
    for(auto out : ctx->m_proxy_output) {
        if(out->getConnectable() == this) return out.get();
    }
    return nullptr;
}
BaseConnectable::OutputProxy * BaseConnectable::exportOutput(BaseNodeContext * ctx, std::string name) {
    if(auto * o = isExportedAsOutput(ctx)) return o;

    std::shared_ptr<OutputProxy> res;

    if(name.empty()) res = std::make_shared<OutputProxy>(this, ctx);
    else res = std::make_shared<OutputProxy>(this, ctx, name);

    ctx->m_proxy_output.insert(res);
    return res.get();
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
