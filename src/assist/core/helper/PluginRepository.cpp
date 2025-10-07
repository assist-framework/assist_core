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
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>

#ifdef __GNUC__

#include <dlfcn.h>
#include <link.h>

#endif

namespace assist::core::helper {

static std::string s_plugin_dir = "";

#ifdef __GNUC__

static std::string os_independent_plugin_name(std::string fileName) {
    int n = 0;
    fileName = FileRepository::fileName(fileName);
    if (fileName.substr(0,3) == "lib")
    {
        // stem done by hand for .so and .a because default stem does not provide satistfying
        // results for plugin names of style .so.0.1 (in this example it returns .so.0)

        if((n = fileName.find(".so"))) fileName = fileName.substr(3,n-3);
        else if ((n = fileName.find(".a"))) fileName = fileName.substr(3,n-2);
        else std::cerr << "substring .so or .a not found in plugin name" << std::endl;
    }

    return fileName;
}

static std::string os_plugin_name(std::string pluginName) {
    return s_plugin_dir + "/plugins/lib" + pluginName + ".so";
}

static std::string os_real_lib_name(std::string pluginName) {
    return s_plugin_dir + "/lib" + pluginName + ".so";
}

static void * load_plugin_internal(std::string pluginName) {
    std::string absolute;

    if (FileRepository::exists(pluginName))
        absolute = pluginName;
    else {
        absolute = os_real_lib_name(pluginName);
        if (! FileRepository::exists(absolute))  return NULL;
    }

    // void * handle = dlopen(absolute.c_str(), RTLD_NOW |RTLD_NOLOAD);
    // if (handle != NULL) return NULL;//library already loaded

    // handle = dlopen(absolute.c_str(), RTLD_GLOBAL|RTLD_NOW);
    // if (handle == NULL) {
    //     std::cerr << "ERROR loading " << absolute << std::endl;
    //     std::cerr << dlerror() << std::endl;
    //     return NULL;
    // }

    // Essaye d'ouvrir avec RTLD_NOW | RTLD_GLOBAL, même si déjà chargé
    void* handle = dlopen(absolute.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!handle) {
        std::cerr << "[PLUGIN ERROR] Failed to load " << absolute << std::endl;
        std::cerr << dlerror() << std::endl;
        return nullptr;
    }

    std::cout << "[PLUGIN] Successfully loaded: " << absolute << std::endl;

    return handle;
}

//////TODO
/// # else windows

#endif

const std::string & PluginRepository::getLibDirPath() {
    return s_plugin_dir;
}

std::string PluginRepository::getPluginDirPath() {
    return s_plugin_dir + "/plugins";
}

static int callback_getPlugin(struct dl_phdr_info *info, size_t /*size*/, void * param) {
    std::set<std::string> & set_result = *((std::set<std::string>*)param);
    std::string fn(info->dlpi_name) ;
    if (! fn.empty()) set_result.insert(fn);

//    std::string dir = FileRepository::getParentDirectory(info->dlpi_name);
//    if(dir == s_plugin_dir) {
//        set_result.insert(os_independent_plugin_name(info->dlpi_name));
//    }

    return 0;
}

static inline std::set<std::string> getAllLoadedPlugins_internal() {
    std::set<std::string> all_plugins;
    dl_iterate_phdr(callback_getPlugin, &all_plugins); // associate library name to creator functions;
    return all_plugins;
}

static bool do_auto_load(std::string file,const std::set<std::string> & all_plugins) {
    std::ifstream ifs(file, std::ios::binary);
    std::string str((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    size_t pos = str.find("autoload=[");

    if (pos == std::string::npos) {
        std::cout << "Autoload string not found in " << file << std::endl;
        return false;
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
            return false;
        }
    }

    std::cout << "[AUTOLOAD] " << file << std::endl;
    if (! load_plugin_internal(file)) {
        std::cerr << "ERROR autoloading " << file << std::endl;
        return false;
    }

    return true;
}

static inline bool is_plugin(const std::string & filename) {
    std::string dir = FileRepository::getParentDirectory(filename);
    return (dir == s_plugin_dir);
}

static inline bool is_auto_loaded(const std::string & filename) {
    std::string plugin = os_independent_plugin_name(filename);

    std::vector<std::string> files;
    FileRepository::listDirectory(s_plugin_dir + "/plugins",files);

    for (unsigned i=0;i<files.size();i++) {
        if (FileRepository::isDirectory(files[i])) continue;

        if (plugin == os_independent_plugin_name(files[i])) {
            return false;
        }
    }

    return true;
}

void PluginRepository::auto_load() {
    std::set<std::string> all_plugins_internal = getAllLoadedPlugins_internal();
    std::set<std::string> all_plugins;
    for (auto it=all_plugins_internal.cbegin();it!=all_plugins_internal.cend();it++) all_plugins.insert(os_independent_plugin_name(*it));

    std::vector<std::string> files;
    FileRepository::listDirectory(s_plugin_dir + "/autoload",files);

    bool dirty_autoload = false;
    for (unsigned i=0;i<files.size();i++) {
        if (FileRepository::isDirectory(files[i])) continue;

        std::string str = os_independent_plugin_name(files[i]);

        auto it=all_plugins.find(str);
        if (it!=all_plugins.cend()) continue;

        std::string suffix("_autoload");

        if (str.length() < suffix.length()) continue;
        if (str.compare(str.length() - suffix.length(), suffix.length(), suffix)) continue;

        dirty_autoload |= do_auto_load(files[i],all_plugins);
    }

    if (dirty_autoload) {
        //std::cout << "DIRTY AUTOLOAD " << std::endl;
        auto_load();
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

void PluginRepository::load_library(const std::string &fileName) {
    std::string plugin = os_independent_plugin_name(fileName);
    std::string absolute = os_real_lib_name(plugin);

    if (! FileRepository::exists(absolute)) {
        std::cerr << "Error the plugin " << absolute << " does not exists" << std::endl;
        return;
    }

    void * handle = load_plugin_internal(plugin);
    if (handle) {
        std::cout << "[PLUGIN] " << plugin << " library loaded" << std::endl;
        auto_load();
    }
}


void PluginRepository::getLoadedPlugins(std::set<std::string> & plugins) {
    std::set<std::string> all_plugins = getAllLoadedPlugins_internal();

    for (auto it=all_plugins.cbegin();it!=all_plugins.cend();it++) {
        if (is_plugin(*it) && ! is_auto_loaded(*it))
            plugins.insert(os_independent_plugin_name(*it));
    }
}

void PluginRepository::getAutoLoadedPlugins(std::set<std::string> & plugins) {
    std::set<std::string> all_plugins = getAllLoadedPlugins_internal();
    for (auto it=all_plugins.cbegin();it!=all_plugins.cend();it++) {
        if (is_plugin(*it) && is_auto_loaded(*it))
            plugins.insert(os_independent_plugin_name(*it));
    }
}

void PluginRepository::getAllOtherPlugins(std::set<std::string> & plugins) {
    std::set<std::string> all_plugins = getAllLoadedPlugins_internal();
    for (auto it=all_plugins.cbegin();it!=all_plugins.cend();it++) {
        if (!is_plugin(*it))
            plugins.insert(os_independent_plugin_name(*it));
    }
}

static int callback_load(struct dl_phdr_info *info, size_t /*size*/, void * /*param*/) {
    if (FileRepository::fileName_NoExt(info->dlpi_name) == "libassist_core") {
        s_plugin_dir = FileRepository::getParentDirectory(info->dlpi_name);
        return 1;
    }

    return 0;
}

static int initModule() {
    dl_iterate_phdr(callback_load, NULL); // associate library name to creator functions;
    return 0;
}

struct PluginSearch {
    const void * data;
    std::string plugin_name;
};


static int callback_load_find_plugin_name(struct dl_phdr_info *info, size_t /*size*/, void * param) {
    PluginSearch * search = (PluginSearch*) param;
    ElfW(Addr) addr = (ElfW(Addr))search->data;

    for (int i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr)* hdr = &info->dlpi_phdr[i];
        ElfW(Addr) start = info->dlpi_addr + hdr->p_vaddr;
        ElfW(Addr) end = info->dlpi_addr + hdr->p_vaddr + hdr->p_memsz;

        if (addr>=start && addr<end) {
            search->plugin_name = os_independent_plugin_name(info->dlpi_name).c_str();
            return 1;
        }
    }

    return 0;
}

//try to find the name where data has been instantiated
std::string PluginRepository::getPluginName(const void* data) {
    PluginSearch search;
    search.data = data;
    search.plugin_name = "Plugin not found";

    dl_iterate_phdr(callback_load_find_plugin_name, &search);

    return search.plugin_name;
}

static int findPath = initModule();
}

