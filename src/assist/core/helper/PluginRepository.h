#pragma once

#include <string>
#include <set>

namespace assist::core::helper {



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

    //try to find the name where data has been instantiated
    static std::string getPluginName(const void* data);

    static std::string getBinaryDir();

    static void * getHandle(const std::string & pluginName);

};

}
