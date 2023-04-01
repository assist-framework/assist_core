#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>

namespace assist::core::helper {



class PluginRepository {
public:

    static void load_plugin(const std::string & fileName);

    static void add_auto_load(const std::string & regex);

    static void getLoadedPlugins(std::set<std::string> &plugins);

    static void getAutoLoadedPlugins(std::set<std::string> &plugins);

    static std::string getPluginDirPath();

};

}
