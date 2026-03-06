#include <assist/core/model/Base.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/model/nodes/BlockNode.h>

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

enum class FlowDir {
    Input,
    Output
};

static ContainerContext* findLCA(ContainerContext* a, ContainerContext* b) {
    std::vector<ContainerContext*> pa;
    std::vector<ContainerContext*> pb;

    for (; a; a = a->getParent())
        pa.push_back(a);

    for (; b; b = b->getParent())
        pb.push_back(b);

    int i = pa.size() - 1;
    int j = pb.size() - 1;

    ContainerContext* lca = nullptr;

    while (i >= 0 && j >= 0 && pa[i] == pb[j])
    {
        lca = pa[i];
        i--;
        j--;
    }

    return lca;
}

static BaseConnectable* resolveUpInput(BaseConnectable* start,ContainerContext* target) {
    BaseConnectable* current = start;
    if (!current) return nullptr;

    ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();

    while (ctx && ctx != target) {
        if (ctx == assist::core::Context::getRootContext())
            return current; // autorisé au root

        current = ctx->exportInput(current);
        if (!current) return nullptr;

        ctx = ctx->getParent();
    }

    return current;
}

static BaseConnectable* resolveUpOutput(BaseConnectable* start,ContainerContext* target) {
    BaseConnectable* current = start;
    if (!current) return nullptr;

    ContainerContext* ctx = start->getConnectableOwner()->getContainerContext();

    while (ctx && ctx != target) {
        if (ctx == assist::core::Context::getRootContext())
            return current;

        current = ctx->exportOutput(current);
        if (!current) return nullptr;

        ctx = ctx->getParent();
    }

    return current;
}

bool BaseConnectable::validate_input_path(BaseConnectable * dst) {
    auto srcCtx = getConnectableOwner()->getContainerContext();
    auto dstCtx = dst->getConnectableOwner()->getContainerContext();

    if (srcCtx == dstCtx) return true;

    ContainerContext* lca = findLCA(srcCtx, dstCtx);

    if (!lca) return false;

    BaseConnectable* a = resolveUpInput(this, lca);
    BaseConnectable* b = resolveUpOutput(dst, lca);

    return a && b;
}

bool BaseConnectable::validate_output_path(BaseConnectable * dst) {
    auto srcCtx = getConnectableOwner()->getContainerContext();
    auto dstCtx = dst->getConnectableOwner()->getContainerContext();

    if (srcCtx == dstCtx) return true;

    ContainerContext* lca = findLCA(srcCtx, dstCtx);

    if (!lca) return false;

    BaseConnectable* a = resolveUpOutput(this, lca);
    BaseConnectable* b = resolveUpInput(dst, lca);

    return a && b;
}



static core::BaseConnectable * getConnectableInDataNode(core::BaseDataNode * node,const std::string & name) {
    if (name.empty()) return node;

    for (auto it=node->getParams().cbegin();it!=node->getParams().cend();it++) {
        if ((*it)->getName() == name) {
            if (auto c = (*it)->getConnectable())
                return c;
        }
    }

    return NULL;
}

static core::BaseConnectable * getConnectableInTaskNode(core::TaskNode * tasknode,const std::string & name) {
    for (auto it=tasknode->getParams().cbegin();it!=tasknode->getParams().cend();it++) {
        if ((*it)->getName() == name) {
            if (auto c = (*it)->getConnectable())
                return c;
        }
    }
    for (auto it=tasknode->getLinks().cbegin();it!=tasknode->getLinks().cend();it++) if ((*it)->getName() == name) return *it;
    for (auto it=tasknode->getDataOuts().cbegin();it!=tasknode->getDataOuts().cend();it++) if ((*it)->getName() == name) return *it;

    for (unsigned i=0;i<tasknode->getTasks().size();i++) {
        auto task = tasknode->getTasks()[i];
        for (auto it=task->getOutputSignals().cbegin();it!=task->getOutputSignals().cend();it++) if ((*it)->getName() == name) return *it;
    }

    return NULL;
}

static inline void splitFirst(const std::string& path,std::string& head,std::string& tail)
{
    size_t dot = path.find('.');
    size_t slash = path.find('/');

    size_t pos;

    if (dot == std::string::npos) pos = slash;
    else if (slash == std::string::npos) pos = dot;
    else pos = std::min(dot, slash);

    if (pos == std::string::npos) {
        head = path;
        tail.clear();
    } else {
        head = path.substr(0, pos);
        tail = path.substr(pos + 1);
    }
}

static core::BaseConnectable * getConnectableInBlock(core::BlockNode * block, const std::string & path) {
    if (!block || path.empty())
        return nullptr;

    std::string head, tail;
    splitFirst(path, head, tail);

    for (auto & input : block->getInputs())
        if (input->getName() == head)
            return input.get();

    for (auto & output : block->getOutputs())
        if (output->getName() == head)
            return output.get();

    if (auto child = block->getNode(head)) {
        if (tail.empty())
            return dynamic_cast<core::BaseConnectable*>(child);
        return core::BaseConnectable::GetConnectableFactory::invoke(child, tail);
    }

    return nullptr;
}

static core::BaseConnectable * getConnectableInGroup(core::GroupNode * group, const std::string & path) {
    if (!group || path.empty())
        return nullptr;

    std::string head, tail;
    splitFirst(path, head, tail);

    for (auto & input : group->getInputs())
        if (input->getName() == head)
            return input.get();

    for (auto & output : group->getOutputs())
        if (output->getName() == head)
            return output.get();

    if (auto child = group->getNode(head)) {
        if (tail.empty())
            return dynamic_cast<core::BaseConnectable*>(child);
        return core::BaseConnectable::GetConnectableFactory::invoke(child, tail);
    }

    return nullptr;
}

static core::BaseConnectable * getConnectableInContext(core::Context * context, const std::string & path) {
    if (!context || path.empty()) return nullptr;

    std::string head, tail;
    splitFirst(path, head, tail);

    if (auto child = context->getNode(head)) {
        if (tail.empty())
            return dynamic_cast<core::BaseConnectable*>(child);
        return core::BaseConnectable::GetConnectableFactory::invoke(child, tail);
    }

    return nullptr;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    BaseConnectable::GetConnectableFactory::add<core::Context>(&getConnectableInContext);
    BaseConnectable::GetConnectableFactory::add<core::BaseDataNode>(&getConnectableInDataNode);
    BaseConnectable::GetConnectableFactory::add<core::TaskNode>(&getConnectableInTaskNode);
    BaseConnectable::GetConnectableFactory::add<core::BlockNode>(&getConnectableInBlock);
    BaseConnectable::GetConnectableFactory::add<core::GroupNode>(&getConnectableInGroup);
}

}
