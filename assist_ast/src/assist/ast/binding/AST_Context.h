#pragma once

#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/model/nodes/BlockNode.h>

namespace assist::ast {

namespace AST_Context {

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
            auto node = AstNodeElement::create(n->getClassName(),
                                               n->getTemplateName(),
                                               n->getNamespaceName());

            if (AstSaveFactory::invoke(n,node.get())) {
                root->addChild(node);
                node->bind(n);
            }
        }

        root->bind(ctx);
        return true;
    }

    static bool load(core::Context * ctx, AstElement * elmt) {
        AstRootElement * root = elmt->as<AstRootElement>();
        if (!root) return false;

        //load plugins
        for (auto e : root->getPlugins()) {
            assist::core::helper::PluginRepository::load_plugin(e);
        }

        ctx->clear();

        for (auto e : root->getChilds())
            load_node(ctx,e.get());

        root->load_connections();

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

