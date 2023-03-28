#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>

namespace assist::core::helper {



class PluginRepository {
public:

    static void load_plugin(std::string fileName);

    static void load_gl_plugins(bool b);

    static void load_qt_plugins(bool b);

    static void getLoadedPlugins(std::set<std::string> &plugins);

    static std::string getPluginDirPath();

};

}
