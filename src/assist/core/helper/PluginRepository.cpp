#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <set>
#include <map>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <stdlib.h>

#ifdef __GNUC__
#include <dlfcn.h>
#include <link.h>
#endif

namespace assist::core::helper {

static std::string s_plugin_dir = "";
static std::map<std::string, std::vector<std::string>> s_autoload_map; // plugin -> dépendances

#ifdef __GNUC__

static std::string os_independent_plugin_name(const std::string& fileName) {
    std::string name = FileRepository::fileName(fileName);
    if (name.substr(0,3) == "lib") {
        size_t n = std::string::npos;
        if ((n = name.find(".so")) != std::string::npos) name = name.substr(3, n-3);
        else if ((n = name.find(".a")) != std::string::npos) name = name.substr(3, n-3);
        else std::cerr << "[PLUGIN] Warning: unknown extension in " << name << std::endl;
    }
    return name;
}

static std::string os_plugin_name(const std::string& pluginName) {
    return s_plugin_dir + "/plugins/lib" + pluginName + ".so";
}

static std::string os_real_lib_name(const std::string& pluginName) {
    return s_plugin_dir + "/lib" + pluginName + ".so";
}

static void* load_plugin_internal(const std::string& pluginName) {
    std::string absolute;

    if (FileRepository::exists(pluginName)) absolute = pluginName;
    else {
        absolute = os_real_lib_name(pluginName);
        if (!FileRepository::exists(absolute)) return nullptr;
    }

    void* handle = dlopen(absolute.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!handle) {
        std::cerr << "[PLUGIN ERROR] Failed to load " << absolute << std::endl;
        std::cerr << dlerror() << std::endl;
        return nullptr;
    }

    std::cout << "[PLUGIN] Successfully loaded: " << absolute << std::endl;
    return handle;
}

#endif

const std::string& PluginRepository::getLibDirPath() {
    return s_plugin_dir;
}

std::string PluginRepository::getPluginDirPath() {
    return s_plugin_dir + "/plugins";
}

// ======================= Utilities =======================

static inline bool is_plugin(const std::string& filename) {
    std::string dir = FileRepository::getParentDirectory(filename);
    return (dir == s_plugin_dir);
}

static inline bool is_auto_loaded(const std::string& filename) {
    std::string plugin = os_independent_plugin_name(filename);
    return s_autoload_map.find(plugin) != s_autoload_map.end();
}

static bool do_auto_load_from_map(const std::string& plugin_name, const std::set<std::string>& all_plugins) {
    auto it = s_autoload_map.find(plugin_name);
    if (it == s_autoload_map.end()) return false;

    for (const auto& dep : it->second) {
        if (all_plugins.find(dep) == all_plugins.end()) return false;
    }

    if (!load_plugin_internal(plugin_name)) {
        std::cerr << "[AUTOLOAD ERROR] Failed to load " << plugin_name << std::endl;
        return false;
    }

    std::cout << "[AUTOLOAD] Loaded: " << plugin_name << std::endl;
    return true;
}

// ======================= Core functions =======================

void PluginRepository::auto_load() {
    std::set<std::string> all_plugins_internal;
    dl_iterate_phdr([](struct dl_phdr_info* info, size_t, void* param)->int{
        std::set<std::string>& set_result = *(std::set<std::string>*)param;
        std::string fn(info->dlpi_name);
        if (!fn.empty()) set_result.insert(os_independent_plugin_name(fn));
        return 0;
    }, &all_plugins_internal);

    bool dirty_autoload = false;
    for (const auto& entry : s_autoload_map) {
        const std::string& plugin_name = entry.first;
        if (all_plugins_internal.find(plugin_name) != all_plugins_internal.end()) continue;
        dirty_autoload |= do_auto_load_from_map(plugin_name, all_plugins_internal);
    }

    if (dirty_autoload) auto_load();
}

void PluginRepository::load_plugin(const std::string &fileName) {
    std::string plugin = os_independent_plugin_name(fileName);
    std::string absolute = os_plugin_name(plugin);

    if (!FileRepository::exists(absolute)) {
        std::cerr << "[PLUGIN ERROR] " << absolute << " does not exist" << std::endl;
        return;
    }

    if (load_plugin_internal(plugin)) auto_load();
}

void PluginRepository::load_library(const std::string &fileName) {
    std::string plugin = os_independent_plugin_name(fileName);
    std::string absolute = os_real_lib_name(plugin);

    if (!FileRepository::exists(absolute)) {
        std::cerr << "[PLUGIN ERROR] " << absolute << " does not exist" << std::endl;
        return;
    }

    if (load_plugin_internal(plugin)) {
        std::cout << "[PLUGIN] Library loaded: " << plugin << std::endl;
        auto_load();
    }
}

// ======================= Plugin listing =======================

void PluginRepository::getLoadedPlugins(std::set<std::string>& plugins) {
    std::set<std::string> all_plugins_internal;
    dl_iterate_phdr([](struct dl_phdr_info* info, size_t, void* param)->int{
        std::set<std::string>& set_result = *(std::set<std::string>*)param;
        std::string fn(info->dlpi_name);
        if (!fn.empty()) set_result.insert(os_independent_plugin_name(fn));
        return 0;
    }, &all_plugins_internal);

    for (auto& p : all_plugins_internal) {
        if (is_plugin(p) && !is_auto_loaded(p)) plugins.insert(p);
    }
}

void PluginRepository::getAutoLoadedPlugins(std::set<std::string>& plugins) {
    std::set<std::string> all_plugins_internal;
    dl_iterate_phdr([](struct dl_phdr_info* info, size_t, void* param)->int{
        std::set<std::string>& set_result = *(std::set<std::string>*)param;
        std::string fn(info->dlpi_name);
        if (!fn.empty()) set_result.insert(os_independent_plugin_name(fn));
        return 0;
    }, &all_plugins_internal);

    for (auto& p : all_plugins_internal) {
        if (is_plugin(p) && is_auto_loaded(p)) plugins.insert(p);
    }
}

void PluginRepository::getAllOtherPlugins(std::set<std::string>& plugins) {
    std::set<std::string> all_plugins_internal;
    dl_iterate_phdr([](struct dl_phdr_info* info, size_t, void* param)->int{
        std::set<std::string>& set_result = *(std::set<std::string>*)param;
        std::string fn(info->dlpi_name);
        if (!fn.empty()) set_result.insert(os_independent_plugin_name(fn));
        return 0;
    }, &all_plugins_internal);

    for (auto& p : all_plugins_internal) {
        if (!is_plugin(p)) plugins.insert(p);
    }
}

// ======================= Plugin name by address =======================

struct PluginSearch { const void* data; std::string plugin_name; };

static int callback_load_find_plugin_name(struct dl_phdr_info* info, size_t, void* param) {
    PluginSearch* search = (PluginSearch*)param;
    ElfW(Addr) addr = (ElfW(Addr))search->data;

    for (int i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr)* hdr = &info->dlpi_phdr[i];
        ElfW(Addr) start = info->dlpi_addr + hdr->p_vaddr;
        ElfW(Addr) end   = start + hdr->p_memsz;

        if (addr >= start && addr < end) {
            search->plugin_name = os_independent_plugin_name(info->dlpi_name);
            return 1;
        }
    }
    return 0;
}

std::string PluginRepository::getPluginName(const void* data) {
    PluginSearch search;
    search.data = data;
    search.plugin_name = "Plugin not found";

    dl_iterate_phdr(callback_load_find_plugin_name, &search);
    return search.plugin_name;
}

// ======================= Autoload map parser =======================

static void parse_autoload_file(const std::string& file) {
    std::ifstream ifs(file, std::ios::binary);
    if (!ifs) return;

    std::string content((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
    size_t pos = content.find("autoload=[");
    if (pos == std::string::npos) return;

    size_t end = content.find("]", pos);
    std::string deps_str = content.substr(pos + 10, end - pos - 10);

    std::vector<std::string> dep_list;
    std::stringstream ss(deps_str);
    std::string item;
    while (std::getline(ss, item, ';')) dep_list.push_back(item);

    std::string plugin_name = FileRepository::fileName(file);
    s_autoload_map[plugin_name] = dep_list;
}


static void parse_autoload_map_file(const std::string& file) {
    std::ifstream ifs(file);
    if (!ifs.is_open()) {
        std::cerr << "[AUTOLOAD ERROR] Unable to open map file: " << file << std::endl;
        return;
    }

    std::string line;
    while (std::getline(ifs, line)) {
        // Ignore lignes vides ou commentaires
        if (line.empty() || line[0] == '#') continue;

        size_t colon_pos = line.find(':');
        if (colon_pos == std::string::npos) continue;

        std::string plugin = line.substr(0, colon_pos);
        std::string deps_str = line.substr(colon_pos + 1);

        std::vector<std::string> dep_list;
        std::stringstream ss(deps_str);
        std::string dep;
        while (std::getline(ss, dep, ';')) {
            if (!dep.empty())
                dep_list.push_back(dep);
        }

        s_autoload_map[plugin] = dep_list;
    }

    std::cout << "[AUTOLOAD] Parsed autoload map file: " << file << std::endl;
}

// ======================= Init plugin dir =======================

static int callback_load(struct dl_phdr_info* info, size_t, void*) {
    if (FileRepository::fileName_NoExt(info->dlpi_name) == "libassist_core") {
        char abs_path[4096];
        if (realpath(info->dlpi_name, abs_path)) {
            std::cout << "Resolved path = " << abs_path << std::endl;
            s_plugin_dir = FileRepository::getParentDirectory(abs_path);
        } else {
            // fallback si realpath échoue
            s_plugin_dir = FileRepository::getParentDirectory(info->dlpi_name);
        }
        return 1;
    }
    return 0;
}

static int initModule() {
    dl_iterate_phdr(callback_load, NULL); // associate library name to creator functions;

    std::string autoload_path = s_plugin_dir + "/autoload";
    if (FileRepository::exists(autoload_path)) {
        if (FileRepository::isDirectory(autoload_path)) {
            // === Ancien code ===
            std::vector<std::string> files;
            FileRepository::listDirectory(autoload_path, files);

            for (const auto& f : files) {
                if (FileRepository::isDirectory(f)) continue;
                parse_autoload_file(f);
            }
        } else {
            // === Nouveau format ===
            parse_autoload_map_file(autoload_path);
        }
    }

    return 0;
}

static int findPath = initModule();

} // namespace assist::core::helper
