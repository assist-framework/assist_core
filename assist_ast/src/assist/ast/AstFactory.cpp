#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>

namespace assist::ast {

AstConnectionPath compute_path_from_context(core::RootContext * ) {
    return {};
}

AstConnectionPath compute_path_from_node(core::BaseNode * node) {
    return {node->getName(),""};
}

AstConnectionPath compute_path_from_datanode(core::BaseDataNode * node) {
    return {node->getName(),""};
}

AstConnectionPath compute_path_from_connectable(core::BaseConnectable * c) {
    if (c->getConnectableOwner()) {
        auto path_owner = AstGetConnectablePathFactory::invoke(c->getConnectableOwner());
        if (path_owner.node_attribute.size())
            return {path_owner.path_node,path_owner.node_attribute + "." + c->getName()};
        else
            return {path_owner.path_node,c->getName()};
    } else {
        return {"",c->getName()};
    }
}

AstConnectionPath compute_path_from_proxy_input(core::InputProxy * c) {
    if(c->getNodeContext()) {
        return {c->getNodeContext()->getName(),c->getName()};
    } else {
        return {"",c->getName()};
    }
}

AstConnectionPath compute_path_from_proxy_output(core::OutputProxy * c) {
    if (c->getNodeContext()) {
        return {c->getNodeContext()->getName(),c->getName()};
    } else {
        return {"",c->getName()};
    }
}

static core::BaseConnectable * getConnectableInBaseNode(core::BaseNode * node,const AstConnectionPath & path) {
    // A BlockNode is both a BaseNode and a context. Resolve its public proxy
    // name before looking at the child Data's private name.
    if (auto * context = dynamic_cast<core::BaseNodeContext *>(node)) {
        for (auto * proxy : context->inputProxies())
            if (proxy->getName() == path.node_attribute) return proxy->getConnectable();
        for (auto * proxy : context->outputProxies())
            if (proxy->getName() == path.node_attribute) return proxy->getConnectable();
    }
    for (auto c : node->getConnectable())
        if (c->getName() == path.node_attribute) return c;

    return NULL;
}

static core::BaseConnectable * getConnectableInDataNode(core::BaseDataNode * node,const AstConnectionPath & path) {
    if (path.node_attribute == "value" || path.node_attribute == node->getName()) return node;
    return getConnectableInBaseNode(node,path);
}

static void debugContext(const char * where, core::BaseNodeContext * context, const AstConnectionPath & path) {
    std::cerr << "[AST DEBUG][Path] " << where
              << " context='" << (context ? context->getName() : "<null>")
              << "' request=" << path << std::endl;
    if(!context)return;

    std::cerr << "[AST DEBUG][Path]   nodes:";
    for(auto * n:context->getNodes())
        std::cerr << " [" << n->getName() << ":" << n->getClassName() << "]";
    std::cerr << std::endl;

    std::cerr << "[AST DEBUG][Path]   connectables:";
    for(auto * c:context->getConnectable())
        std::cerr << " [" << c->getName() << ":" << core::helper::NameDecoder::decodeClassName(typeid(*c)) << "]";
    std::cerr << std::endl;

    std::cerr << "[AST DEBUG][Path]   output proxies:";
    for(auto * p:context->outputProxies())
        std::cerr << " [" << p->getName() << "]";
    std::cerr << std::endl;
}

static void debugContext(const char * where, core::RootContext * context, const AstConnectionPath & path) {
    std::cerr << "[AST DEBUG][Path] " << where
              << " context='<root>'"
              << " request=" << path << std::endl;
    if(!context)return;

    std::cerr << "[AST DEBUG][Path]   nodes:";
    for(auto * n:context->getNodes())
        std::cerr << " [" << n->getName() << ":" << n->getClassName() << "]";
    std::cerr << std::endl;
}

static core::BaseConnectable * getConnectableInBaseNodeContext(core::BaseNodeContext * context, const AstConnectionPath & path) {
    if (!context) return nullptr;

    if (! path.path_node.empty()) {
        if (auto child = context->getNode(path.path_node)) {
            if (path.node_attribute.empty()) {
                if (auto* relay = dynamic_cast<core::BaseSignalRelayNode*>(child))
                    return relay->relayOutput();
                return dynamic_cast<core::BaseConnectable*>(child);
            }
            return AstGetConnectableFactory::invoke(child, {"",path.node_attribute});
        }
        // Older linear-system scenes named the signal-only relay directly
        // ("solve" or "compliance"). The current graph owns both outputs on
        // one linearProblem task. Resolve the old spelling while a resave
        // writes the explicit linearProblem.solve/compliance path.
        if (path.node_attribute.empty() &&
            (path.path_node == "solve" || path.path_node == "compliance"))
            if (auto* problem = context->getNode("linearProblem"))
                return AstGetConnectableFactory::invoke(problem, {"",path.path_node});
    } else {
        for (auto c : context->getConnectable())
            if (c->getName() == path.node_attribute) return c;

        for (auto input : context->inputProxies())
            if (input->getName() == path.node_attribute)
                return input->getConnectable();

        for (auto output : context->outputProxies())
            if (output->getName() == path.node_attribute)
                return output->getConnectable();
    }

    if (auto * parent = context->getParent())
        if (auto * result = AstGetConnectableFactory::invoke(parent, path))
            return result;
    debugContext("BaseNodeContext miss",context,path);
    return nullptr;
}

static core::BaseConnectable * getConnectableInContext(core::RootContext * context, const AstConnectionPath & path) {
    if (!context) return nullptr;

    if (! path.path_node.empty()) {
        if (auto child = context->getNode(path.path_node)) {
            if (path.node_attribute.empty()) return dynamic_cast<core::BaseConnectable*>(child);
            return AstGetConnectableFactory::invoke(child, {"",path.node_attribute});
        }
    }

    debugContext("RootContext miss",context,path);
    return nullptr;
}

static const bool initPlugin = []() {
    AstGetConnectableFactory::add<core::RootContext>(&getConnectableInContext);
    AstGetConnectableFactory::add<core::BaseDataNode>(&getConnectableInDataNode);
    // ASTGetConnectableFactory::add<core::TaskNode>(&getConnectableInTaskNode);
    AstGetConnectableFactory::add<core::BaseNodeContext>(&getConnectableInBaseNodeContext);
    AstGetConnectableFactory::add<core::BaseNode>(&getConnectableInBaseNode);



    AstGetConnectablePathFactory::add<core::RootContext>(&compute_path_from_context);
    AstGetConnectablePathFactory::add<core::BaseNode>(&compute_path_from_node);
    AstGetConnectablePathFactory::add<core::BaseConnectable>(&compute_path_from_connectable);

    AstGetConnectablePathFactory::add<core::BaseDataNode>(&compute_path_from_datanode);

    AstGetConnectablePathFactory::add<core::InputProxy>(&compute_path_from_proxy_input);
    AstGetConnectablePathFactory::add<core::OutputProxy>(&compute_path_from_proxy_output);
    return true;
}();

}
