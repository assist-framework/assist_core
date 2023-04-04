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
static std::set<std::string> s_auto_load_regex;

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

static inline bool is_auto_loaded_regex(const std::string & plugin,const std::string & regex,const std::set<std::string> & all_plugins) {
    if (plugin.length() < regex.length()) {
        return false;
    }

    std::string main_plugin = plugin.substr(0,plugin.length() - regex.length());
    std::string end_plugin = plugin.substr(plugin.length() - regex.length(),plugin.length());

    if (end_plugin == regex) {
        //make shure there is nother plugin loaded without the regex
        auto it = all_plugins.find(main_plugin);
        return it!=all_plugins.cend();
    }

    return false;
}



static bool isAutoload(std::string file, std::string str_to_search) {
    std::ifstream ifs(file, std::ios::binary);

    std::string str((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());

    size_t pos = str.find("autoload=[");

    if (pos != std::string::npos) {
        size_t end = str.find("]",pos);
        std::string dependencies = str.substr(pos+10, end-pos-10);
        std::cout << "string found at position: " << dependencies << std::endl;
        return true;
    } else
        std::cout << "could not find string" << std::endl;

    return 0;
}


static inline bool is_auto_loaded(const std::string & plugin,const std::set<std::string> & all_plugins) {
    std::vector<std::string> result;
    std::stringstream ss(plugin);
    std::string item;

    //split plugin name at '_'
    while (getline (ss, item, '_')) result.push_back (item);


    for (unsigned i=0;i<result.size();i++) {
        auto it = s_auto_load_regex.find(result[i]);
        if (it != s_auto_load_regex.cend()) return true;
    }

    return false;
}

static void auto_load() {
    std::set<std::string> all_plugins = getAllLoadedPlugins();
    for (const auto & entry : std::filesystem::directory_iterator(s_plugin_dir)) {
        if (! entry.is_regular_file()) continue;

        std::string str = entry.path().stem();
        std::string suffix("_autoload");

        if (str.length() < suffix.length()) continue;
        if (str.compare(str.length() - suffix.length(), suffix.length(), suffix)) continue;

//        std::cout << str << std::endl;
//        return str.size() >= suffix.size() && 0 == str.compare(str.size()-suffix.size(), suffix.size(), suffix);

//        std::string plugin = os_independent_plugin_name(entry.path());
        std::cout << "SEARCH in " << os_independent_plugin_name(str) << " : " << isAutoload(entry.path(),"autoload") <<  std::endl;

//        auto it = all_plugins.find(plugin);
//        if (it!=all_plugins.cend()) continue;

//        if (is_auto_loaded(plugin,all_plugins)) {
//            std::cout << "AUTO LOADING : " << plugin << std::endl;
//            load_plugin_internal(plugin);
//        }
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

void PluginRepository::add_auto_load(const std::string & regex) {
    s_auto_load_regex.insert(regex);
}

void PluginRepository::getLoadedPlugins(std::set<std::string> & plugins) {
    std::set<std::string> all_plugins = getAllLoadedPlugins();
    for (auto it=all_plugins.cbegin();it!=all_plugins.cend();it++) {
        if (! is_auto_loaded(*it,all_plugins))
            plugins.insert(*it);
    }
}

void PluginRepository::getAutoLoadedPlugins(std::set<std::string> & plugins) {
    std::set<std::string> all_plugins = getAllLoadedPlugins();
    for (auto it=all_plugins.cbegin();it!=all_plugins.cend();it++) {
        if (is_auto_loaded(*it,all_plugins))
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

