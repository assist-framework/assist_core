#include <assist/ast/AstPluginState.h>

#include <assist/ast/AstElement.h>
#include <assist/core/helper/PluginRepository.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <set>

namespace assist::ast {
namespace {

std::string trim(std::string value)
{
    const auto first = std::find_if_not(value.begin(), value.end(),
        [](unsigned char c) { return std::isspace(c); });
    const auto last = std::find_if_not(value.rbegin(), value.rend(),
        [](unsigned char c) { return std::isspace(c); }).base();
    if (first >= last)
        return {};
    return std::string(first, last);
}

std::set<std::string> loadedManifestPlugins()
{
    // Persistence is driven by plugin manifests, not by the historical runtime
    // classification of a loaded shared library. A manifest-bearing module can
    // legitimately be reported as an internal/autoload library depending on how
    // it entered the process; it must still obey its persistence policy.
    std::set<std::string> loaded;
    core::helper::PluginRepository::getLoadedPlugins(loaded);
    core::helper::PluginRepository::getAutoLoadedPlugins(loaded);
    core::helper::PluginRepository::getInternalLibs(loaded);
    core::helper::PluginRepository::getSystemLibs(loaded);

    std::set<std::string> result;
    for (const auto & name : loaded)
        if (core::helper::PluginRepository::getPluginMetadata(name))
            result.insert(name);
    return result;
}

bool isAutoLoadPlugin(const std::string & pluginName)
{
    // Auto-load entries are implementation dependencies reconstructed from
    // their prerequisites. They are runtime state, never user persistence:
    // even an explicitly registered auto-load target must not leak into the
    // model or the viewer file.
    const auto * metadata = core::helper::PluginRepository::getPluginMetadata(pluginName);
    if (!metadata)
        return false;

    const auto it = metadata->find("auto-load");
    return it != metadata->end() && !it->second.empty();
}

std::set<std::string> loadedLibrariesForAutoload()
{
    // CMake auto-load dependencies are library target names, not only names of
    // user-selectable plugins.  A bridge commonly depends on assist_core,
    // assist_ast or assist_imgui, which are internal libraries.  Mirror the
    // legacy _autoload resolver by accepting every already loaded category as
    // a satisfied prerequisite. Persistence separately filters loaded libraries
    // through their manifests and persistence metadata.
    std::set<std::string> result;
    core::helper::PluginRepository::getLoadedPlugins(result);
    core::helper::PluginRepository::getAutoLoadedPlugins(result);
    core::helper::PluginRepository::getInternalLibs(result);
    core::helper::PluginRepository::getSystemLibs(result);
    return result;
}

std::string pluginName(const AstInternalDataElement * node)
{
    if (!node || node->getClassName() != AstPluginState::ViewPluginNodeName)
        return {};
    auto attr = node->getAttribute("name");
    return attr && attr->hasValue() ? trim(attr->getValue()) : std::string{};
}

std::string modelPluginName(const AstElement * element)
{
    const auto * node = element ? element->is<AstNodeElement>() : nullptr;
    if (!node || node->getClassName() != AstPluginState::ModelPluginNodeName)
        return {};
    auto attr = node->getAttribute("name");
    return attr && attr->hasValue() ? trim(attr->getValue()) : std::string{};
}

void resolveAutoloads()
{
    bool progress = true;
    while (progress)
    {
        progress = false;
        core::helper::PluginRepository::refreshMetadata();
        auto loaded = loadedLibrariesForAutoload();

        for (const auto & [plugin, metadata] : core::helper::PluginRepository::getPluginMetadata())
        {
            if (loaded.count(plugin))
                continue;
            const auto it = metadata.find("auto-load");
            if (it == metadata.end() || it->second.empty())
                continue;

            bool ready = true;
            for (const auto & rawDependency : it->second)
            {
                const auto dependency = trim(rawDependency);
                if (!dependency.empty() && !loaded.count(dependency))
                {
                    ready = false;
                    break;
                }
            }
            if (!ready)
                continue;

            core::helper::PluginRepository::load_plugin(plugin);
            if (core::helper::PluginRepository::getHandle(plugin))
            {
                progress = true;
                loaded.insert(plugin);
            }
        }
    }
}

} // namespace

bool AstPluginState::loadPlugin(std::string pluginName)
{
    // Own the caller-provided name before refreshing metadata. Plugin browser
    // entries are map keys from PluginRepository::getPluginMetadata(); refresh
    // swaps that map and invalidates every reference into it.
    const auto name = trim(std::move(pluginName));
    if (name.empty())
        return false;

    core::helper::PluginRepository::refreshMetadata();
    core::helper::PluginRepository::load_plugin(name);
    resolveAutoloads();
    return core::helper::PluginRepository::getHandle(name) != nullptr;
}

std::string AstPluginState::persistence(const std::string & pluginName)
{
    const auto values = core::helper::PluginRepository::getPluginMetadataSection(
        pluginName, "persistence");
    if (values.empty())
        return "main";

    const auto value = trim(values.front());
    if (value == "main" || value == "view" || value == "silent")
        return value;

    std::cerr << "[AST plugin] Unknown persistence '" << value << "' for plugin '"
              << pluginName << "'; using main." << std::endl;
    return "main";
}

bool AstPluginState::isUserBrowsable(const std::string & pluginName)
{
    const auto * metadata = core::helper::PluginRepository::getPluginMetadata(pluginName);
    if (!metadata)
        return false;

    // A view plugin is still a real plugin selected by the user; only its save
    // destination differs. Silent implementation bridges and auto-load helpers
    // must not appear in Browse Plugins because users never choose them directly.
    if (persistence(pluginName) == "silent")
        return false;

    return !isAutoLoadPlugin(pluginName);
}

void AstPluginState::addModelPlugin(AstSectionElement * section, const std::string & pluginName)
{
    if (!section || !isModelPluginSection(section->getSectionName()))
        return;

    const auto name = trim(pluginName);
    if (name.empty())
        return;

    for (const auto & child : section->getChilds())
        if (modelPluginName(child.get()) == name)
            return;

    auto node = AstNodeElement::create(ModelPluginNodeName);
    auto attr = AstAttribute::create("name");
    attr->setValue(name);
    node->addAttribute(attr);
    section->addChild(node);
}

void AstPluginState::addModelPlugin(AstRootElement * root, const std::string & pluginName)
{
    if (!root)
        return;

    AstSectionElement * pluginSection = nullptr;
    for (const auto & section : root->getSections())
    {
        if (section && isModelPluginSection(section->getSectionName()))
        {
            pluginSection = section.get();
            break;
        }
    }

    if (!pluginSection)
    {
        auto section = AstSectionElement::create(ModelSectionName);
        pluginSection = section.get();
        root->addSection(section);
    }

    addModelPlugin(pluginSection, pluginName);
}

std::vector<std::string> AstPluginState::modelPlugins(const AstRootElement * root)
{
    std::vector<std::string> result;
    if (!root)
        return result;

    std::set<std::string> seen;
    for (const auto & section : root->getSections())
    {
        if (!section || !isModelPluginSection(section->getSectionName()))
            continue;

        for (const auto & child : section->getChilds())
        {
            const auto name = modelPluginName(child.get());
            if (!name.empty() && seen.insert(name).second)
                result.push_back(name);
        }
    }
    return result;
}

void AstPluginState::saveModelPlugins(AstRootElement * root)
{
    if (!root)
        return;

    // Replace any stale plugin section with the current runtime state. This is
    // important for incremental saves where a plugin may have been unloaded or
    // changed persistence policy since the source file was read.
    std::vector<AstSectionElement::SPtr> sections;
    for (const auto & section : root->getSections())
        if (!section || !isModelPluginSection(section->getSectionName()))
            sections.push_back(section);
    root->setSections(sections);

    const auto loaded = loadedManifestPlugins();
    for (const auto & plugin : loaded)
        if (persistence(plugin) == "main" && !isAutoLoadPlugin(plugin))
            addModelPlugin(root, plugin);
}

void AstPluginState::preloadModelPlugins(AstRootElement * root)
{
    for (const auto & name : modelPlugins(root))
        loadPlugin(name);
}

void AstPluginState::saveViewPlugins(AstInternalDataElement * root)
{
    if (!root)
        return;

    // Keep view serialization deterministic when an AST is reused or saved
    // incrementally: remove only the plugin declarations from the previous
    // save and preserve every other internal-data element (windows, widgets,
    // layout state, ...). The current runtime state is then written exactly
    // once below.
    std::vector<AstInternalDataElement::SPtr> children;
    for (const auto & child : root->getChilds())
        if (!isViewPluginElement(child.get()))
            children.push_back(child);
    root->setChilds(children);

    const auto loaded = loadedManifestPlugins();
    for (const auto & plugin : loaded)
    {
        if (persistence(plugin) != "view" || isAutoLoadPlugin(plugin))
            continue;
        auto node = AstInternalDataElement::create(ViewPluginNodeName);
        auto name = AstAttribute::create("name");
        name->setValue(plugin);
        node->addAttribute(name);
        root->addChild(node);
    }
}

void AstPluginState::preloadViewPlugins(AstInternalDataElement * root)
{
    if (!root)
        return;
    for (const auto & child : root->getChilds())
    {
        if (!isViewPluginElement(child.get()))
            continue;
        const auto name = pluginName(child.get());
        if (!name.empty())
            loadPlugin(name);
    }
}

bool AstPluginState::isModelPluginSection(const std::string & sectionName)
{
    return sectionName == ModelSectionName;
}

bool AstPluginState::isViewPluginElement(const AstInternalDataElement * element)
{
    return element && element->getClassName() == ViewPluginNodeName;
}

} // namespace assist::ast
