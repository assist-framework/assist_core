#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <map>
#include <assist/core/Context.h>
#include <filesystem>

namespace assist::core::helper {

static std::string s_plugin_dir = "";
//static std::set<std::string> s_plugins; //<filename,handle>
static bool s_load_gl_plugins = false;
static bool s_load_qt_plugins = false;

#ifdef __GNUC__

#include <dlfcn.h>
#include <link.h>


static std::string os_independent_plugin_name(std::string fileName) {
    std::filesystem::path path(fileName);

    fileName = path.filename().stem();

    if (fileName.substr(0,3) == "lib")
        fileName = fileName.substr(3);

    return fileName;
}

static std::string os_plugin_name(std::string pluginName) {
    return s_plugin_dir + "/lib" + pluginName + ".so";
}

static void * load_plugin_internal(std::string pluginName) {
    std::string absolute = os_plugin_name(pluginName);

    if (! FileRepository::exists(absolute))  return NULL;

    void * handle = dlopen(absolute.c_str(), RTLD_NOW |RTLD_NOLOAD);
    if (handle != NULL) return NULL;//library already loaded

    handle = dlopen(absolute.c_str(), RTLD_GLOBAL|RTLD_NOW);
    if (handle == NULL) {
        std::cerr << "ERROR loading " << absolute << std::endl;
        std::cerr << dlerror() << std::endl;
        return NULL;
    }

    return handle;
}

//////TODO
/// # else windows

#endif

std::string PluginRepository::getPluginDirPath() {
    return s_plugin_dir;
}

void PluginRepository::load_plugin(std::string fileName) {
    std::string plugin = os_independent_plugin_name(fileName);
    std::string absolute = os_plugin_name(plugin);

    if (! FileRepository::exists(absolute)) {
        std::cerr << "Error the plugin " << absolute << " does not exists" << std::endl;
        return;
    }

    void * handle = load_plugin_internal(plugin);
    if (! handle) return;

    if (s_load_gl_plugins) {
        load_plugin_internal(plugin + "_gl");
    }

    if (s_load_qt_plugins) {
        load_plugin_internal(plugin + "_qt");
    }

    return ;
}

static int callback_getPlugin(struct dl_phdr_info *info, size_t /*size*/, void * param) {
    std::set<std::string> & set_result = *((std::set<std::string>*)param);

    std::string dir = std::filesystem::path(info->dlpi_name).parent_path();
    if(dir == s_plugin_dir) {
        set_result.insert(os_independent_plugin_name(info->dlpi_name));
    }

    return 0;
}

void PluginRepository::getLoadedPlugins(std::set<std::string> & plugins) {
    dl_iterate_phdr(callback_getPlugin, &plugins); // associate library name to creator functions;
}

void PluginRepository::load_gl_plugins(bool b) { s_load_gl_plugins = b; }

void PluginRepository::load_qt_plugins(bool b) { s_load_qt_plugins = b; }







static int callback_load(struct dl_phdr_info *info, size_t /*size*/, void * /*param*/) {
    std::filesystem::path path(info->dlpi_name);

    if (path.filename().stem() == "libassist_core") {
        s_plugin_dir = path.parent_path();
        return 1;
    }

    return 0;
}

static int initModule() {
    dl_iterate_phdr(callback_load, NULL); // associate library name to creator functions;
    return 0;
}

static int findPath = initModule();
}

