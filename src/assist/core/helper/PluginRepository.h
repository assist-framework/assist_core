#pragma once

#include <string>
#include <set>

namespace assist::core::helper {



class PluginRepository {
public:

    static void load_plugin(const std::string & fileName);

    static void load_library(const std::string & fileName);

    static void auto_load();

    static void getLoadedPlugins(std::set<std::string> &plugins);

    static void getAutoLoadedPlugins(std::set<std::string> &plugins);

    static void getAllOtherPlugins(std::set<std::string> &plugins);

    static std::string getPluginDirPath();

    static const std::string & getLibDirPath();

    //try to find the name where data has been instantiated
    static std::string getPluginName(const void* data);

};

}
