#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>

namespace assist::ast {

std::string compute_path_from_context(core::Context * ) {
    return "";
}

std::string compute_path_from_node(core::BaseNode * node) {
    return node->getName();
}

std::string compute_path_from_datanode(core::BaseDataNode * node) {
    return node->getName();
}

std::string compute_path_from_connectable(core::BaseConnectable * c) {
    return (c->getConnectableOwner()) ?
        AstGetConnectablePathFactory::invoke(c->getConnectableOwner()) + "." + c->getName() : c->getName();
}

std::string compute_path_from_proxy_input(core::InputProxy * c) {
    return (c->getNodeContext()) ?
        std::string(c->getNodeContext()->getName()) + "." + c->getName() : c->getName();
}

std::string compute_path_from_proxy_output(core::OutputProxy * c) {
    return (c->getNodeContext()) ?
        std::string(c->getNodeContext()->getName()) + "." + c->getName() : c->getName();
}

static core::BaseConnectable * getConnectableInBaseNode(core::BaseNode * node,const std::string & name) {
    for (auto c : node->getConnectable())
        if (c->getName() == name) return c;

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

static core::BaseConnectable * getConnectableInBaseNodeContext(core::BaseNodeContext * context, const std::string & path) {
    if (!context || path.empty())
        return nullptr;

    for (auto c : context->getConnectable())
        if (c->getName() == path) return c;

    std::string head, tail;
    splitFirst(path, head, tail);

    for (auto input : context->inputProxies())
        if (input->getName() == head)
            return input->getConnectable();

    for (auto output : context->outputProxies())
        if (output->getName() == head)
            return output->getConnectable();

    if (auto child = context->getNode(head)) {
        if (tail.empty())
            return dynamic_cast<core::BaseConnectable*>(child);
        return AstGetConnectableFactory::invoke(child, tail);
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

        return AstGetConnectableFactory::invoke(child, tail);
    }

    return nullptr;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    AstGetConnectableFactory::add<core::Context>(&getConnectableInContext);
    // ASTGetConnectableFactory::add<core::BaseDataNode>(&getConnectableInDataNode);
    // ASTGetConnectableFactory::add<core::TaskNode>(&getConnectableInTaskNode);
    AstGetConnectableFactory::add<core::BaseNodeContext>(&getConnectableInBaseNodeContext);
    AstGetConnectableFactory::add<core::BaseNode>(&getConnectableInBaseNode);



    AstGetConnectablePathFactory::add<core::Context>(&compute_path_from_context);
    AstGetConnectablePathFactory::add<core::BaseNode>(&compute_path_from_node);
    AstGetConnectablePathFactory::add<core::BaseConnectable>(&compute_path_from_connectable);

    AstGetConnectablePathFactory::add<core::BaseDataNode>(&compute_path_from_datanode);

    AstGetConnectablePathFactory::add<core::InputProxy>(&compute_path_from_proxy_input);
    AstGetConnectablePathFactory::add<core::OutputProxy>(&compute_path_from_proxy_output);
}

}
