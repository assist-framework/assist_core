#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>

namespace ros2::flow::helper {

class PluginRepository {
public:

    static bool load_plugin(std::string fileName);

    static void load_gl_plugins(bool b);

    static void load_qt_plugins(bool b);

    static void getLoadedPlugins(std::vector<std::string> &plugins);

};

}
