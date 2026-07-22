#pragma once

#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/model/nodes/BlockNode.h>

namespace assist::ast {

namespace AST_Context {
/*
    void write_proxy_connection_set(core::BaseNodeContext * group, core::InputProxy * p, std::unordered_set<std::string> & connections) {
        for (auto c : p->getConnectable()->connectedTo()) {
            auto dest_ctx = c->getConnectableOwner()->getContainerContext();

            if (dest_ctx == group->getParent()) { // spectific case the node is directly in the same context as the group
                connections.insert(BaseConnectionLoading::linkStr() + AstGetConnectablePathFactory::invoke(c));
            } else {
                auto lca = core::BaseNodeContext::findLCA(group,dest_ctx);
                if (lca != group->getParent()) continue;
                while (dest_ctx && dest_ctx->getParent() !=  lca) dest_ctx = dest_ctx->getParent();

                if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(dest_ctx)) {
                    auto p_out = node_ctx->findExportedAsOutput(c);
                    if (! p_out) continue;
                    connections.insert(BaseConnectionLoading::linkStr() + AstGetConnectablePathFactory::invoke(p_out));
                }
            }
        }
    }

    void write_proxy_connection_set(core::BaseNodeContext * group, core::OutputProxy * p, std::unordered_set<std::string> & connections) {
        for (auto c : p->getConnectable()->connectedTo()) {
            auto dest_ctx = c->getConnectableOwner()->getContainerContext();

            if (dest_ctx == group->getParent()) { // spectific case the node is directly in the same context as the group
                connections.insert(BaseConnectionLoading::linkStr() +  c->getConnectableOwner()->getName() + "." +  c->getName());
            } else {
                auto lca = core::BaseNodeContext::findLCA(group,dest_ctx);
                if (lca != group->getParent()) continue;
                while (dest_ctx && dest_ctx->getParent() !=  lca) dest_ctx = dest_ctx->getParent();

                if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(dest_ctx)) {
                    auto p_in = node_ctx->findExportedAsInput(c);
                    if (! p_in) continue;
                    connections.insert(BaseConnectionLoading::linkStr() +  node_ctx->getName() + "." +  p_in->getName());
                }
            }
        }
    }

    void write_proxy_connection(core::BaseNodeContext * group, AstElement * child,core::InputProxy * p) {
        if (p->isMultiplex()) return;

        std::unordered_set<std::string> links;
        write_proxy_connection_set(group,p,links);

        if (! links.empty()) {
            std::string append;
            for (auto c : links) {
                if (! append.empty()) append+=';';
                append+=c;
            }
            auto attr = child->writeAttribute(p->getName(),append);
            attr->bind(p);
        }
    }

    void write_proxy_connection(core::BaseNodeContext * group, AstElement * child,core::OutputProxy * p) {
        if (p->isMultiplex()) return;

        std::unordered_set<std::string> links;
        write_proxy_connection_set(group,p,links);

        if (! links.empty()) {
            std::string append;
            for (auto c : links) {
                if (! append.empty()) append+=';';
                append+=c;
            }
            auto attr = child->writeAttribute(p->getName(),append);
            attr->bind(p);
        }
    }


    void write_mplex_connection(core::BaseNodeContext * group, AstElement * child,core::BaseMultiplexorLinkInputAccessor * m) {
        std::unordered_set<std::string> links;

        for (auto p : group->inputProxies()) {
            if (p->getMultiplex() != m) continue;
            write_proxy_connection_set(group,p,links);
        }

        if (! links.empty()) {
            std::string append;
            for (auto c : links) {
                if (! append.empty()) append+=';';
                append+=c;
            }
            auto attr = child->writeAttribute(m->getName(),append);
            attr->bind(m);
        }
    }

    void write_mplex_connection(core::BaseNodeContext * group, AstElement * child,core::BaseMultiplexorSignalInputAccessor * m) {
        std::unordered_set<std::string> links;

        for (auto p : group->inputProxies()) {
            if (p->getMultiplex() != m) continue;
            write_proxy_connection_set(group,p,links);
        }

        if (! links.empty()) {
            std::string append;
            for (auto c : links) {
                if (! append.empty()) append+=';';
                append+=c;
            }
            auto attr = child->writeAttribute(m->getName(),append);
            attr->bind(m);
        }
    }

    void write_mplex_connection(core::BaseNodeContext * group, AstElement * child,core::BaseMultiplexorLinkOutputAccessor * m) {
        std::unordered_set<std::string> links;

        for (auto p : group->outputProxies()) {
            if (p->getMultiplex() != m) continue;
            write_proxy_connection_set(group,p,links);
        }

        if (! links.empty()) {
            std::string append;
            for (auto c : links) {
                if (! append.empty()) append+=';';
                append+=c;
            }
            auto attr = child->writeAttribute(m->getName(),append);
            attr->bind(m);
        }
    }

    void write_mplex_connection(core::BaseNodeContext * group, AstElement * child,core::BaseMultiplexorSignalOutputAccessor * m) {
        std::unordered_set<std::string> links;

        for (auto p : group->outputProxies()) {
            if (p->getMultiplex() != m) continue;
            write_proxy_connection_set(group,p,links);
        }

        if (! links.empty()) {
            std::string append;
            for (auto c : links) {
                if (! append.empty()) append+=';';
                append+=c;
            }
            auto attr = child->writeAttribute(m->getName(),append);
            attr->bind(m);
        }
    }


    static void read_connection_attribute(core::ContainerContext* c, core::BaseProxy * p, AstRootElement * root, AttributeElement * attr) {
        if (attr == NULL) return;

        std::string value = attr->get();
        auto tokens = read_links(p->getConnectable(),
                                 p->getNodeContext()->getParent(),
                                 root,
                                 BaseConnectionLoading::splitLinks(value));

        if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c))
            tokens = export_connectable(p->getConnectable(),ctx,tokens);

        if (! tokens.empty()) {
            std::cerr << "[AST] " << p->getConnectable()->getName() << " cannot read attribute " << attr->Value() << " tokens : " << std::endl;
            for (auto t : tokens) std::cerr << " " << t << std::endl;
        }
        attr->bind(p);
    }
*/
    static bool save(core::Context * ctx, AstElement * elmt) {
        AstRootElement * root = elmt->as<AstRootElement>();
        if (!root) return false;

        std::set<std::string> plugins;
        assist::core::helper::PluginRepository::getLoadedPlugins(plugins);

        //plugins
        for (auto it=plugins.cbegin();it!=plugins.cend();it++) {
            if ((*it) == "assist_ast") continue;

            root->addPlugin(it->c_str());
        }

        //other
        for (auto n : ctx->getNodes()) {
            if (dynamic_cast<core::BaseDataNode*>(n)) {
                auto datanode = AstNodeElement::create(n->getClassName(),
                                                       n->getTemplateName(),
                                                       n->getNamespaceName());

                if (AstSaveFactory::invoke(n,datanode.get())) {
                    root->addData(datanode);
                    datanode->bind(n);
                }
            } else if (dynamic_cast<core::BaseNodeContext*>(n)) {
                auto node = AstContextElement::create(n->getClassName(),
                                                      n->getTemplateName(),
                                                      n->getNamespaceName());

                if (AstSaveFactory::invoke(n,node.get())) {
                    root->addContext(node);
                    node->bind(n);
                }
            } else {
                auto node = AstNodeElement::create(n->getClassName(),
                                                   n->getTemplateName(),
                                                   n->getNamespaceName());

                if (AstSaveFactory::invoke(n,node.get())) {
                    root->addNode(node);
                    node->bind(n);
                }
            }
        }

        root->bind(ctx);
        return true;
    }

    template<class T>
    static void load_internal(T * ctx, AstElement * elmt) {
        AstNodeElement * node = elmt->as<AstNodeElement>();
        if (!node) return;

        assist::core::BaseObjectDescription arg;
        arg.className = node->getClassName();
        arg.templateName = node->getTemplateName();
        arg.namespaceName = node->getNamespaceName();

        core::BaseNode::SPtr obj = core::ObjectFactory::create(&arg);

        if (obj == NULL) {
            std::cerr << "[AST] Error cannot create Task with type " << arg.className << std::endl;
            return;
        }

        ctx->moveNode(obj);

        if (AstLoadFactory::invoke(obj,node))
            node->bind(obj.get());
    }

    void load_connections() {

    }

    static bool load(core::Context * ctx, AstElement * elmt) {
        AstRootElement * root = elmt->as<AstRootElement>();
        if (!root) return false;

        //load plugins
        for (auto e : root->getPlugins()) {
            assist::core::helper::PluginRepository::load_plugin(e);
        }

        ctx->clear();

        for (auto e : root->getData()) load_internal(ctx,e.get());
        for (auto e : root->getNodes()) load_internal(ctx,e.get());
        for (auto e : root->getContext()) load_internal(ctx,e.get());

        load_connections();

        //Last pass to initialize the datas
        // initializeDataFromXML(rootElement);
        ctx->initContext();

        elmt->bind(ctx);

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::Context>(&load);
        AstSaveFactory::add<core::Context>(&save);
    }
}

}

