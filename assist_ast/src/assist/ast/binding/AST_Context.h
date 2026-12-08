#pragma once
#include <cstdlib>

#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstPluginState.h>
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

        for (auto n : ctx->getDynamicNodes()) {
            auto node = AstNodeElement::create(n->getClassName());
            if (AstSaveFactory::invoke(n,node.get())) {
                section->addChild(node);
                node->bind(n);
            }
        }

        root->addSection(section);

        // The plugin repository is process-wide, whereas RequiredPlugin
        // declarations belong to the current scene. A reload/save must not
        // import plugins loaded for an earlier or unrelated scene.
        const auto options = ctx->internalData().get_or_create<AstWriteOptions>();
        if (options->m_loaded_model) {
            for (const auto& plugin : AstPluginState::modelPlugins(options->m_loaded_model.get()))
                AstPluginState::addModelPlugin(root, plugin);
        } else {
            // A newly created scene has no source manifest to preserve.
            AstPluginState::saveModelPlugins(root);
        }
        root->bind(ctx);
        return true;
    }

    static bool load(core::RootContext * ctx, AstElement * elmt) {
        AstRootElement * root = elmt->as<AstRootElement>();
        if (!root) return false;

        // Plugin declarations are deliberately interpreted before any regular
        // model node. This guarantees factories from persisted plugins exist
        // before load_section tries to instantiate their components.
        ast_failed_node_creations = 0;
        AstPluginState::preloadModelPlugins(root);

        // An explicitly required plugin may provide no model component in
        // this scene, so missing-plugin errors cannot be detected solely by
        // counting failed node creations. Preserve the original model until
        // every required plugin is available.
        unsigned missingPlugins = 0;
        for (const auto& plugin : AstPluginState::modelPlugins(root)) {
            if (!core::helper::PluginRepository::getHandle(plugin)) {
                ++missingPlugins;
                std::cerr << "[AST Load] Required plugin unavailable: "
                          << plugin << std::endl;
            }
        }

        for (auto s : root->getSections()) {
            if (!s || AstPluginState::isModelPluginSection(s->getSectionName()))
                continue;
            load_section(ctx,s.get());
        }

        const bool connectionsLoaded = root->load_connections();
        // The scene inventory can validate node creation and connections
        // separately from potentially expensive initialization. Normal scene
        // loading always initializes the context.
        const char* skipInit = std::getenv("ASSIST_SCENE_TEST_SKIP_INIT");
        if (!skipInit || skipInit[0] != '1' || skipInit[1] != '\0')
            ctx->initContext();
        elmt->bind(ctx);
        const bool complete = !missingPlugins && !ast_failed_node_creations && connectionsLoaded;
        ctx->internalData().get_or_create<AstWriteOptions>()->m_loaded_model_complete = complete;
        if (!complete) {
            std::cerr << "\033[31m\033[1m\n======[ AST Loading Error ]=====\n"
                      << "[AST Load] Incomplete model: " << missingPlugins
                      << " required plugin(s) unavailable, "
                      << ast_failed_node_creations
                      << " component creation failure(s), connections "
                      << (connectionsLoaded ? "restored" : "incomplete")
                      << ". The original scene cannot be overwritten. Use Save As to create a clean recovery scene."
                      << "\n================================\033[0m" << std::endl;
        }
        // Keep partially restored legacy scenes open for inspection and repair.
        // The persistence layer checks m_loaded_model_complete before writing.
        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::RootContext>(&load);
        AstSaveFactory::add<core::RootContext>(&save);
    
        return true;
    }();
}

}
