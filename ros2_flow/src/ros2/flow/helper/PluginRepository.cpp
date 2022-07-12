#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>
#include <map>

namespace ros2::flow::helper {

static std::set<std::string> s_plugins; //<filename,handle>
static bool s_load_gl_plugins = false;
static bool s_load_qt_plugins = false;
static std::set<PluginRepository::Listener*> s_pluginListeners;

void * load_plugin_filename(std::string absolute) {
    void * handle = dlopen(absolute.c_str(), RTLD_NOW |RTLD_NOLOAD);
    if (handle != NULL) return NULL;//library already loaded

    handle = dlopen(absolute.c_str(), RTLD_GLOBAL|RTLD_NOW);
    if (handle == NULL) {
        std::cerr << "ERROR loading " << absolute << std::endl;
        std::cerr << dlerror() << std::endl;
        return NULL;
    }

//    char * error;
//    dlerror();    /* Clear any existing error */
//    void (*initPlugin)(void);
//    *(void **) (&initPlugin) = dlsym(handle, "initPlugin");
//    if ((error = dlerror()) != NULL)  {
//        fprintf(stderr, "%s\n", error);
//    } else {
//        initPlugin();
//    }

    return handle;
}

void PluginRepository::load_plugin(std::string fileName) {
    if (fileName.substr(0,3) == "lib")
        fileName = fileName.substr(3);

    if (s_plugins.find(fileName) != s_plugins.cend()) {
//        std::cerr << "Error the plugin " << fileName << " is already loaded" << std::endl;
        return;
    }

    std::string absolute_no_ext = FileRepository::getApplicationDirPath() + "/../plugins/lib" + fileName;
    std::string absolute = absolute_no_ext + ".so";

    void * handle = load_plugin_filename(absolute);

    if (! handle) return;

//    s_plugins[fileName] = handle;

    if (s_load_gl_plugins) {
        if (FileRepository::exists(absolute_no_ext + "_gl.so"))
            load_plugin_filename(absolute_no_ext + "_gl.so");
    }

    if (s_load_qt_plugins) {
        if (FileRepository::exists(absolute_no_ext + "_qt.so"))
            load_plugin_filename(absolute_no_ext + "_qt.so");
    }

    return ;
}

void PluginRepository::registerPlugin(std::string plugin) {
    if (s_plugins.find(plugin) != s_plugins.end()) return;

    s_plugins.insert(plugin);
    for (auto it=s_pluginListeners.cbegin();it!=s_pluginListeners.cend();it++) {
        (*it)->pluginLoaded(plugin);
    }
}

void PluginRepository::getLoadedPlugins(std::vector<std::string> & plugins) {
    for (auto it=s_plugins.cbegin();it!=s_plugins.cend();it++)
        plugins.push_back(*it);
}

void PluginRepository::load_gl_plugins(bool b) { s_load_gl_plugins = b; }

void PluginRepository::load_qt_plugins(bool b) { s_load_qt_plugins = b; }

void PluginRepository::addListener(PluginRepository::Listener * l) {
    s_pluginListeners.insert(l);
}

void PluginRepository::delListener(PluginRepository::Listener * l) {
    s_pluginListeners.erase(l);
}

}

