#include <assist/ast/AstPluginMetadata.h>

#include <assist/core/helper/PluginRepository.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <unordered_map>
#include <vector>

namespace assist::ast {
namespace {

struct LoaderRoute {
    std::string plugin;
    std::string ast;
};

std::unordered_map<std::string, LoaderRoute> s_routes;

std::string normalizeExtension(std::string extension)
{
    if (extension.empty())
        return extension;
    if (extension.front() != '.')
        extension.insert(extension.begin(), '.');
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return extension;
}

// AST owns this deliberately small grammar. A manifest line is a whitespace
// separated set of key=value fields, for example:
//   extension=.ts ast=scene
//   extensions=.flow,.xml ast=scene
//   extension=.view ast=view
// Unknown keys are ignored so the grammar can be extended without changing
// the generic core metadata parser.
std::unordered_map<std::string, std::string> parseFields(const std::string & line)
{
    std::unordered_map<std::string, std::string> fields;
    std::istringstream input(line);
    std::string token;
    while (input >> token)
    {
        const auto equal = token.find('=');
        if (equal == std::string::npos || equal == 0)
            continue;
        fields[token.substr(0, equal)] = token.substr(equal + 1);
    }
    return fields;
}

std::vector<std::string> splitExtensions(const std::string & value)
{
    std::vector<std::string> extensions;
    std::istringstream input(value);
    std::string token;
    while (std::getline(input, token, ','))
    {
        token = normalizeExtension(token);
        if (!token.empty())
            extensions.push_back(std::move(token));
    }
    return extensions;
}

} // namespace

void AstPluginMetadata::refresh()
{
    core::helper::PluginRepository::refreshMetadata();
    s_routes.clear();

    const auto & manifests = core::helper::PluginRepository::getPluginMetadata();
    for (const auto & [pluginName, metadata] : manifests)
    {
        const auto sectionIt = metadata.find("ast-loader");
        if (sectionIt == metadata.end())
            continue;

        for (const std::string & line : sectionIt->second)
        {
            const auto fields = parseFields(line);
            const auto extensionIt = fields.find("extension");
            const auto extensionsIt = fields.find("extensions");
            const auto astIt = fields.find("ast");
            const std::string ast = astIt == fields.end() ? std::string{} : astIt->second;

            std::vector<std::string> extensions;
            if (extensionIt != fields.end())
                extensions = splitExtensions(extensionIt->second);
            if (extensionsIt != fields.end())
            {
                auto more = splitExtensions(extensionsIt->second);
                extensions.insert(extensions.end(), more.begin(), more.end());
            }

            for (const std::string & extension : extensions)
            {
                const auto [it, inserted] = s_routes.emplace(
                    extension, LoaderRoute{pluginName, ast});
                if (!inserted && it->second.plugin != pluginName)
                {
                    std::cerr << "[AST metadata] Extension '" << extension
                              << "' is advertised by both '" << it->second.plugin
                              << "' and '" << pluginName << "'. Keeping '"
                              << it->second.plugin << "'." << std::endl;
                }
            }
        }
    }
}

std::vector<std::string> AstPluginMetadata::extensions(const std::string & astType)
{
    // File dialogs are punctual metadata refresh boundaries too. This keeps the
    // format list current without continuously polling the plugin directory.
    refresh();

    std::vector<std::string> result;
    result.reserve(s_routes.size());
    for (const auto & [extension, route] : s_routes)
        if (astType.empty() || route.ast == astType)
            result.push_back(extension);

    std::sort(result.begin(), result.end());
    return result;
}

bool AstPluginMetadata::loadForExtension(const std::string & extension)
{
    // File loads/saves are intentionally refresh boundaries. This lets newly
    // installed plugin manifests become visible without a continuous poll.
    refresh();

    const auto it = s_routes.find(normalizeExtension(extension));
    if (it == s_routes.end())
        return false;

    core::helper::PluginRepository::load_plugin(it->second.plugin);
    return true;
}

} // namespace assist::ast
