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
#include <iostream>
#include <fstream>
#include <string>

namespace assist::core::helper {

static std::string s_plugin_dir = "";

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
    return s_plugin_dir + "/plugins";
}

static int callback_getPlugin(struct dl_phdr_info *info, size_t /*size*/, void * param) {
    std::set<std::string> & set_result = *((std::set<std::string>*)param);

    std::string dir = std::filesystem::path(info->dlpi_name).parent_path();
    if(dir == s_plugin_dir) {
        set_result.insert(os_independent_plugin_name(info->dlpi_name));
    }

    return 0;
}

static inline std::set<std::string> getAllLoadedPlugins() {
    std::set<std::string> all_plugins;
    dl_iterate_phdr(callback_getPlugin, &all_plugins); // associate library name to creator functions;
    return all_plugins;
}

static void do_auto_load(std::string file,const std::set<std::string> & all_plugins) {
    std::ifstream ifs(file, std::ios::binary);
    std::string str((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    size_t pos = str.find("autoload=[");

    if (pos == std::string::npos) {
        std::cout << "Autoload string not found in " << file << std::endl;
        return;
    }

    size_t end = str.find("]",pos);
    std::string dependencies = str.substr(pos+10, end-pos-10);


    std::vector<std::string> dep_list;
    std::stringstream ss(dependencies);
    std::string item;

    //split plugin name at '_'
    while (getline (ss, item, ';')) dep_list.push_back(item);


    for (unsigned i=0;i<dep_list.size();i++) {
        auto it=all_plugins.find(dep_list[i]);
        if (it==all_plugins.cend()) {
//            std::cout << os_independent_plugin_name(file) << " DEPENDENCY NOT SATISFIED " << dep_list[i] << std::endl;
            return;
        }
    }

    if (! load_plugin_internal(os_independent_plugin_name(file))) std::cerr << "ERROR autoloading " << file << std::endl;
    else std::cout << "AUTOLOADING : " << file << std::endl;
}


static inline bool is_auto_loaded(const std::string & filename) {
    std::string plugin = os_independent_plugin_name(filename);

    for (const auto & entry : std::filesystem::directory_iterator(s_plugin_dir + "/plugins")) {
        if (! entry.is_regular_file()) continue;

        if (plugin == os_independent_plugin_name(entry.path())) {
            return false;
        }
    }

    return true;
}

static void auto_load() {
    std::set<std::string> all_plugins = getAllLoadedPlugins();
//    for (auto it=all_plugins.cbegin();it!=all_plugins.cend();it++) {
//        std::cout << "LOADED : " << *it << std::endl;
//    }

    for (const auto & entry : std::filesystem::directory_iterator(s_plugin_dir)) {
        if (! entry.is_regular_file()) continue;

        std::string str = os_independent_plugin_name(entry.path());

        auto it=all_plugins.find(str);
        if (it!=all_plugins.cend()) continue;

        std::string suffix("_autoload");

        if (str.length() < suffix.length()) continue;
        if (str.compare(str.length() - suffix.length(), suffix.length(), suffix)) continue;

        do_auto_load(entry.path(),all_plugins);
    }
}

void PluginRepository::load_plugin(const std::string &fileName) {
    std::string plugin = os_independent_plugin_name(fileName);
    std::string absolute = os_plugin_name(plugin);

    if (! FileRepository::exists(absolute)) {
        std::cerr << "Error the plugin " << absolute << " does not exists" << std::endl;
        return;
    }

    void * handle = load_plugin_internal(plugin);
    if (handle) auto_load();
}

void PluginRepository::getLoadedPlugins(std::set<std::string> & plugins) {
    std::set<std::string> all_plugins = getAllLoadedPlugins();
    for (auto it=all_plugins.cbegin();it!=all_plugins.cend();it++) {
        if (! is_auto_loaded(*it))
            plugins.insert(*it);
    }
}

void PluginRepository::getAutoLoadedPlugins(std::set<std::string> & plugins) {
    std::set<std::string> all_plugins = getAllLoadedPlugins();
    for (auto it=all_plugins.cbegin();it!=all_plugins.cend();it++) {
        if (is_auto_loaded(*it))
            plugins.insert(*it);
    }
}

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

