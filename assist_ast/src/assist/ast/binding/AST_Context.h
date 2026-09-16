#pragma once

#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/ast/binding/AST_Utils.h>

namespace assist::ast {

namespace AST_Context {

    static bool save(core::RootContext * ctx, AstElement * elmt) {
        auto root = elmt->as<AstRootElement>();
        if (!root) return false;

        auto section = AstSectionElement::create();
        section->bind(ctx);

        //other
        for (auto n : ctx->getNodes()) {
            auto node = AstNodeElement::create(n->getClassName());


            if (AstSaveFactory::invoke(n,node.get())) {
                section->addChild(node);
                node->bind(n);
            }
        }

        root->addSection(section);
        root->bind(ctx);
        return true;
    }

    static bool load(core::RootContext * ctx, AstElement * elmt) {
        AstRootElement * root = elmt->as<AstRootElement>();
        if (!root) return false;

        // ctx->clear();

        for (auto s : root->getSections()) {
            load_section(ctx,s.get());
        }

        root->load_connections();

        //Last pass to initialize the datas
        // initializeDataFromXML(rootElement);
        ctx->initContext();

        elmt->bind(ctx);

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::RootContext>(&load);
        AstSaveFactory::add<core::RootContext>(&save);
    }
}

}

