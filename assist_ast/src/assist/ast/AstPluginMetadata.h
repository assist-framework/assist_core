#pragma once

#include <string>
#include <vector>

namespace assist::ast {

// AST-specific interpretation of generic plugin manifest strings.
// The core only stores [section] -> lines; this class owns the semantics of
// [ast-loader] and therefore keeps extension routing out of assist_core.
class AstPluginMetadata {
public:
    // Re-read plugin manifests and rebuild the extension -> plugin table.
    // Intended for punctual boundaries (file load / explicit plugin load), not
    // for update/render loops.
    static void refresh();

    // Return extensions advertised by manifests without loading parser plugins.
    // When astType is non-empty, only routes with that ast=... value are kept.
    static std::vector<std::string> extensions(const std::string & astType = {});

    // Ensure the plugin advertised for this extension is loaded. Returns false
    // when no manifest claims the extension.
    static bool loadForExtension(const std::string & extension);
};

} // namespace assist::ast
