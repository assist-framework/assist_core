#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>

namespace ros2::flow::helper {



class PluginRepository {
public:

    class Listener {
    public:

        virtual void pluginLoaded(std::string plugin) = 0;

    };


    static void load_plugin(std::string fileName);

    static void load_gl_plugins(bool b);

    static void load_qt_plugins(bool b);

    static void getLoadedPlugins(std::vector<std::string> &plugins);

    static void registerPlugin(std::string plugin);

    static void addListener(Listener * l);

    static void delListener(Listener * l);
};

}
