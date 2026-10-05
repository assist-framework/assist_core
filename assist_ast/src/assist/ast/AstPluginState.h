#pragma once

#include <string>
#include <vector>

namespace assist::ast {

class AstRootElement;
class AstSectionElement;
class AstInternalDataElement;

// Semantic interpretation of plugin manifests owned by assist_ast.
// PluginRepository remains a generic [section] -> text-lines store.
class AstPluginState {
public:
    static constexpr const char * ModelSectionName = "plugins";
    static constexpr const char * ModelPluginNodeName = "Plugin";
    static constexpr const char * ViewPluginNodeName = "RequiredPlugin";

    // Load a plugin and resolve manifest [auto-load] declarations whose
    // prerequisites are now all loaded. The name is intentionally taken by
    // value: loading refreshes the metadata registry, so callers are allowed to
    // pass a string reference originating from that registry without keeping a
    // dangling reference across refreshMetadata().
    static bool loadPlugin(std::string pluginName);

    // Persistence is a semantic string owned here. Missing metadata defaults to
    // "main" for backward compatibility. Known values are main/view/silent;
    // unknown values are treated as main and diagnosed.
    static std::string persistence(const std::string & pluginName);

    // The interactive plugin browser shows only plugins a user can explicitly
    // choose to load. View-persistent plugins are still real user plugins and
    // remain visible; silent and auto-load bridge plugins stay hidden.
    static bool isUserBrowsable(const std::string & pluginName);

    // Model plugin declarations live in the dedicated AST section named
    // ModelSectionName. Parsers may populate this section while reading and
    // writers serialize it in their native syntax (@plugins / RequiredPlugin).
    static void addModelPlugin(AstRootElement * root, const std::string & pluginName);
    static void addModelPlugin(AstSectionElement * section, const std::string & pluginName);
    static std::vector<std::string> modelPlugins(const AstRootElement * root);

    static void saveModelPlugins(AstRootElement * root);
    static void preloadModelPlugins(AstRootElement * root);

    static void saveViewPlugins(AstInternalDataElement * root);
    static void preloadViewPlugins(AstInternalDataElement * root);

    static bool isModelPluginSection(const std::string & sectionName);
    static bool isViewPluginElement(const AstInternalDataElement * element);
};

} // namespace assist::ast
