#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>

namespace ros2::flow::helper {

class PluginListener {
public:

    virtual void pluginLoaded(std::string plugin) = 0;

};

class PluginRepository {
public:

    static void load_plugin(std::string fileName);

    static void load_gl_plugins(bool b);

    static void load_qt_plugins(bool b);

    static void getLoadedPlugins(std::vector<std::string> &plugins);

    static void registerPlugin(std::string plugin);

    static void addListener(PluginListener * l);

    static void delListener(PluginListener * l);
};

}
