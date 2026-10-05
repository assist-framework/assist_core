#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

namespace assist::core::helper {

// The core deliberately assigns no meaning to manifest sections. A section is
// only a name and an ordered list of text lines; AST, GUI and other plugins
// interpret the sections they own.
using PluginMetadataSection = std::vector<std::string>;
using PluginMetadata = std::map<std::string, PluginMetadataSection>;
using PluginMetadataMap = std::map<std::string, PluginMetadata>;

class PluginRepository {
public:

    static void load_plugin(const std::string & fileName);

    static void getLoadedPlugins(std::set<std::string> &plugins);

    static void getAutoLoadedPlugins(std::set<std::string> &plugins);

    static void getInternalLibs(std::set<std::string> &plugins);

    static void getSystemLibs(std::set<std::string> &plugins);

    static std::string getPluginDirPath();

    static const std::string & getLibDirPath();

    static void update_libraries();

    // Parse all plugin manifest files. This is intentionally explicit: callers
    // refresh at startup or at meaningful boundaries (for example before a
    // plugin load), never continuously in a frame/update loop.
    static void refreshMetadata();

    // Lazily performs the first metadata scan, then returns the cached strings.
    static const PluginMetadataMap & getPluginMetadata();

    static const PluginMetadata * getPluginMetadata(const std::string & pluginName);

    // Convenience accessor which still keeps section semantics outside core.
    static PluginMetadataSection getPluginMetadataSection(
        const std::string & pluginName,
        const std::string & section);

    //try to find the name where data has been instantiated
    static std::string getPluginName(const void* data);

    static std::string getBinaryDir();

    static void * getHandle(const std::string & pluginName);

};

}
