#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <algorithm>
#include <cctype>
#include <set>
#include <map>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>
#include <string>
#include <filesystem>
#include <chrono>

#ifdef __GNUC__
#include <dlfcn.h>
#include <link.h>
#endif

#define PATH_MAX 4096

namespace assist::core::helper {

namespace {

PluginMetadataMap s_pluginMetadata;
bool s_metadataInitialized = false;

std::string trimMetadataLine(std::string value)
{
    const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

PluginMetadata parsePluginManifest(const std::filesystem::path & path)
{
    PluginMetadata metadata;
    std::ifstream input(path);
    if (!input.is_open())
        return metadata;

    std::string currentSection;
    std::string line;
    while (std::getline(input, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        const std::string stripped = trimMetadataLine(line);
        if (stripped.empty() || stripped.front() == '#' || stripped.front() == ';')
            continue;

        if (stripped.size() >= 2 && stripped.front() == '[' && stripped.back() == ']')
        {
            currentSection = trimMetadataLine(stripped.substr(1, stripped.size() - 2));
            if (!currentSection.empty())
                metadata.try_emplace(currentSection);
            continue;
        }

        if (!currentSection.empty())
            metadata[currentSection].push_back(stripped);
    }

    return metadata;
}

} // namespace

struct LibraryInfo {
    std::string path;
    std::string name;
    bool isPlugin;
    bool isAutoload;
    bool isAutoloaded;
    bool isInternal;
};

static std::string s_plugin_dir = "";
static std::map<std::string, std::set<std::string>> s_autoload_pending_dependencies; // plugin dependencies from [auto-load] manifests

static std::set<std::string> s_plugins_set; // list of plugins from _plugins file
static std::set<std::string> s_autoload_set; // plugins declaring an [auto-load] manifest section

static std::map<void *, LibraryInfo> s_loaded_libs;
static bool s_dirty = true;
static bool s_autoloading = false;
static unsigned long s_revision = 0;
static void* (*real_dlopen)(const char*, int) = nullptr;

#ifdef __GNUC__

extern "C" void* dlopen(const char* filename, int flag) {
    if (!real_dlopen) {
        real_dlopen =
                //(void* (*)(const char*, int))dlsym(RTLD_NEXT, "dlopen");
                (void* (*)(const char*, int))dlvsym(RTLD_NEXT, "dlopen", "GLIBC_2.2.5");
    }

    void* handle = real_dlopen(filename, flag);
    if (handle && filename) s_dirty = true;
    return handle;
}

static std::string os_independent_plugin_name(const std::string& fileName) {
    std::string name = FileRepository::fileName(fileName);

    // Retirer le préfixe "lib"
    if (name.rfind("lib", 0) == 0) {
        name = name.substr(3);
    }

    // Extensions connues
    const std::vector<std::string> exts = {
        ".so", ".dll", ".dylib", ".a"
    };

    for (const auto& ext : exts) {
        size_t pos = name.find(ext);
        if (pos != std::string::npos) {
            name = name.substr(0, pos);
            break;
        }
    }

    return name;
}

static bool isPlugin(const std::string& name) {
    return s_plugins_set.find(name) != s_plugins_set.cend();
}

static bool isAutoload(const std::string& name) {
    return s_autoload_set.find(name) != s_autoload_set.cend();
}

static std::filesystem::path pluginDirectory() {
    const std::filesystem::path lib(s_plugin_dir);
    if (lib.empty())
        return {};
    const auto sibling = lib.parent_path() / "plugins";
    if (std::filesystem::is_directory(sibling))
        return sibling;
    return lib / "plugins";
}

static bool isSharedObject(const std::filesystem::path& file) {
    const auto name = file.filename().string();
    return file.extension() == ".so" || name.find(".so.") != std::string::npos;
}

static std::string os_real_lib_name(const std::string& pluginName) {
    const auto filename = "lib" + pluginName + ".so";
    const auto plugin = pluginDirectory() / filename;
    if (std::filesystem::exists(plugin))
        return plugin.string();
    return (std::filesystem::path(s_plugin_dir) / filename).string();
}

static void remove_lib_from_autoload(const std::string& loaded_name) {
    for (auto it = s_autoload_pending_dependencies.begin(); it != s_autoload_pending_dependencies.end(); ++it) {
        it->second.erase(loaded_name);
    }
}

static bool load_plugin_internal(const std::string &filename, bool deferIndex = false) {
    const bool profile = std::getenv("ASSIST_PROFILE_PLUGIN_LOAD") != nullptr;
    const auto start = std::chrono::steady_clock::now();
    void* h = dlopen(filename.c_str(), RTLD_NOW | RTLD_GLOBAL);
    const auto loaded = std::chrono::steady_clock::now();

    if (!h) {
        if (profile)
            std::cerr << "[ASSIST_PROFILE_PLUGIN] dlopen_failed " << filename << std::endl;
        return false;
    }
    s_dirty = true;

    // Autoload resolves dependencies in batches. Indexing after each dlopen
    // would rescan every already loaded shared object and recursively start
    // another autoload wave before the current one is complete.
    if (!deferIndex)
        PluginRepository::update_libraries();
    if (profile) {
        const auto indexed = std::chrono::steady_clock::now();
        const auto milliseconds = [](auto from, auto to) {
            return std::chrono::duration<double, std::milli>(to - from).count();
        };
        std::cerr << "[ASSIST_PROFILE_PLUGIN] " << filename
                  << " dlopen_ms=" << milliseconds(start, loaded)
                  << " index_ms=" << milliseconds(loaded, indexed) << std::endl;
    }
    return true;
}

static void autoload() {
    if (s_autoloading) return;
    s_autoloading = true;
    while (true) {
        std::vector<std::string> ready_plugins;
        for (const auto& [plugin_name, dependencies] : s_autoload_pending_dependencies) {
            if (dependencies.empty())
                ready_plugins.push_back(plugin_name);
        }
        if (ready_plugins.empty()) break;

        for (const auto& plugin_name : ready_plugins)
            s_autoload_pending_dependencies.erase(plugin_name);

        for (const auto& plugin_name : ready_plugins) {
            const std::string filename = os_real_lib_name(plugin_name);
            if (!load_plugin_internal(filename, true)) {
                std::cerr << "[AUTOLOAD ERROR] Failed to load plugin: "
                          << plugin_name << " (" << dlerror() << ")" << std::endl;
            }
        }

        // Record newly loaded libraries once per dependency wave. The
        // callback removes their names from the remaining dependency sets.
        PluginRepository::update_libraries();
    }
    s_autoloading = false;
}

static int callback_libraries(struct dl_phdr_info *info, size_t , void * ) {
    if (!info->dlpi_name) return 1;

    void* base_addr = reinterpret_cast<void*>(info->dlpi_addr);
    auto it = s_loaded_libs.find(base_addr);
    if (it != s_loaded_libs.cend()) return 0; // already treated;


    std::string name(info->dlpi_name);
    if (name.empty()) return 0;

    LibraryInfo & lib_info = s_loaded_libs[base_addr];

    char abs_path[PATH_MAX];
    if (! realpath(name.c_str(), abs_path)) {
//        std::cerr << "Cannot find path for library " << name << std::endl;
        lib_info.path = name;
    } else {
        lib_info.path = std::string(abs_path);
    }

    lib_info.name = os_independent_plugin_name(lib_info.path);    
    lib_info.isAutoload = isAutoload(lib_info.name);
    // Autoload targets are ordinary plugin manifests carrying an [auto-load]
    // section. That section is the source of truth for runtime categories and
    // persistence; no sidecar _autoload registry is required.
    lib_info.isPlugin = isPlugin(lib_info.name) && !lib_info.isAutoload;
    lib_info.isAutoloaded = s_autoloading;

    if (lib_info.name=="assist_core") {
        s_plugin_dir = lib_info.path.substr(0, lib_info.path.find_last_of('/')); // directory
    }

    const auto directory = std::filesystem::path(lib_info.path).parent_path();
    lib_info.isInternal = !s_plugin_dir.empty() &&
                          (directory == s_plugin_dir || directory == pluginDirectory());

    if (lib_info.isAutoload) {
        std::cout << "[AUTOLOAD] Loaded: " << lib_info.path << std::endl;
    }

    remove_lib_from_autoload(lib_info.name);

    return 0;
}

void * PluginRepository::getHandle(const std::string & pluginName) {
    for (auto it = s_loaded_libs.begin(); it != s_loaded_libs.end(); ++it) {
        if (it->second.name == pluginName) return it->first;
    }
    return NULL;
}

void PluginRepository::update_libraries() {
    if (!s_dirty) return;
    s_dirty = false;
    s_revision++;

    dl_iterate_phdr(callback_libraries, NULL); // associate library name to creator functions;

    autoload();
}

#endif

// ======================= Core functions =======================

const std::string& PluginRepository::getLibDirPath() {
    return s_plugin_dir;
}

std::string PluginRepository::getPluginDirPath() {
    return pluginDirectory().string();
}

void PluginRepository::load_plugin(const std::string& fileName)
{
    const std::filesystem::path requested(fileName);

    // Case 1:
    // Plugin manifest selected from the plugins directory.
    //
    // Those files are only plugin markers. They are not shared libraries.
    if (requested.has_parent_path())
    {
        const std::filesystem::path parent = requested.parent_path();

        if (parent.filename() == "plugins" && !isSharedObject(requested))
        {
            const std::string plugin = requested.filename().string();

            update_libraries();

            if (getHandle(plugin))
                return;

            const auto name = "lib" + plugin + ".so";
            auto library = parent / name;
            if (!std::filesystem::exists(library))
                library = parent.parent_path() / name; // Previous lib/plugins layout.

            if (!std::filesystem::exists(library))
            {
                std::cerr
                    << "[PLUGIN ERROR] "
                    << library
                    << " does not exist"
                    << std::endl;
                return;
            }

            if (!load_plugin_internal(library.string()))
            {
                std::cerr
                    << "[PLUGIN ERROR] Cannot load plugin "
                    << plugin
                    << " : "
                    << dlerror()
                    << std::endl;
            }

            return;
        }
    }

    // Case 2:
    // Logical plugin name, e.g. "assist_sofa".
    if (!requested.is_absolute() && !requested.has_parent_path())
    {
        const std::string plugin =
            os_independent_plugin_name(fileName);

        update_libraries();

        if (getHandle(plugin))
            return;

        const std::string library =
            os_real_lib_name(plugin);

        if (!std::filesystem::exists(library))
        {
            std::cerr
                << "[PLUGIN ERROR] "
                << library
                << " does not exist"
                << std::endl;
            return;
        }

        if (!load_plugin_internal(library))
        {
            std::cerr
                << "[PLUGIN ERROR] Cannot load plugin "
                << plugin
                << " : "
                << dlerror()
                << std::endl;
        }

        return;
    }

    // Case 3:
    // Explicit shared-library path.
    if (!std::filesystem::exists(requested))
    {
        std::cerr
            << "[PLUGIN ERROR] File "
            << fileName
            << " does not exist"
            << std::endl;
        return;
    }

    const std::string plugin =
        os_independent_plugin_name(fileName);

    update_libraries();

    if (getHandle(plugin))
        return;

    if (!load_plugin_internal(requested.string()))
    {
        std::cerr
            << "[PLUGIN ERROR] Cannot load file "
            << fileName
            << " : "
            << dlerror()
            << std::endl;
    }
}

void PluginRepository::refreshMetadata()
{
    PluginMetadataMap refreshed;
    const std::filesystem::path pluginDir(getPluginDirPath());

    if (!std::filesystem::exists(pluginDir) ||
        !std::filesystem::is_directory(pluginDir))
    {
        s_pluginMetadata.clear();
        s_metadataInitialized = true;
        return;
    }

    std::error_code ec;
    for (const auto & entry : std::filesystem::directory_iterator(pluginDir, ec))
    {
        if (ec)
            break;
        if (!entry.is_regular_file() || isSharedObject(entry.path()))
            continue;

        const std::string pluginName = entry.path().filename().string();
        refreshed.emplace(pluginName, parsePluginManifest(entry.path()));
    }

    if (ec)
        std::cerr << "[PLUGIN METADATA] Cannot scan " << pluginDir
                  << ": " << ec.message() << std::endl;

    s_pluginMetadata.swap(refreshed);
    s_metadataInitialized = true;
}

const PluginMetadataMap & PluginRepository::getPluginMetadata()
{
    if (!s_metadataInitialized)
        refreshMetadata();
    return s_pluginMetadata;
}

const PluginMetadata * PluginRepository::getPluginMetadata(const std::string & pluginName)
{
    const auto & all = getPluginMetadata();
    const auto it = all.find(pluginName);
    return it == all.end() ? nullptr : &it->second;
}

PluginMetadataSection PluginRepository::getPluginMetadataSection(
    const std::string & pluginName,
    const std::string & section)
{
    const PluginMetadata * metadata = getPluginMetadata(pluginName);
    if (!metadata)
        return {};

    const auto it = metadata->find(section);
    return it == metadata->end() ? PluginMetadataSection{} : it->second;
}

void PluginRepository::getLoadedPlugins(std::set<std::string>& plugins) {
    // Ensure libraries/plugins are up to date
    update_libraries();

    for (auto it = s_loaded_libs.begin(); it != s_loaded_libs.end(); ++it) {
        const LibraryInfo& lib = it->second;
        if (lib.isPlugin)
            plugins.insert(lib.name);
    }
}

void PluginRepository::getAutoLoadedPlugins(std::set<std::string>& plugins) {
    // Ensure libraries/plugins are up to date
    update_libraries();

    for (auto it = s_loaded_libs.begin(); it != s_loaded_libs.end(); ++it) {
        const LibraryInfo& lib = it->second;
        if (! lib.isPlugin && lib.isAutoload)
            plugins.insert(lib.name);
    }
}

void PluginRepository::getInternalLibs(std::set<std::string>& plugins) {
    // Ensure libraries/plugins are up to date
    update_libraries();

    for (auto it = s_loaded_libs.begin(); it != s_loaded_libs.end(); ++it) {
        const LibraryInfo& lib = it->second;
        if (!lib.isPlugin && ! lib.isAutoload && lib.isInternal)
            plugins.insert(lib.name);
    }
}

void PluginRepository::getSystemLibs(std::set<std::string>& plugins) {
    // Ensure libraries/plugins are up to date
    update_libraries();

    for (auto it = s_loaded_libs.begin(); it != s_loaded_libs.end(); ++it) {
        const LibraryInfo& lib = it->second;
        if (!lib.isPlugin && ! lib.isAutoload && !lib.isInternal)
            plugins.insert(lib.name);
    }
}



// ======================= Parse plugin manifests =======================
static void parse_plugin_set() {
    s_plugins_set.clear();
    s_autoload_set.clear();
    s_autoload_pending_dependencies.clear();

    const auto plugin_dir = pluginDirectory();

    if (!std::filesystem::exists(plugin_dir) || !std::filesystem::is_directory(plugin_dir)) {
        std::cerr << "[PLUGIN ERROR] Plugin directory does not exist: " << plugin_dir << std::endl;
        return;
    }

    for (const auto& entry : std::filesystem::directory_iterator(plugin_dir)) {
        if (!entry.is_regular_file() || isSharedObject(entry.path()))
            continue;

        const std::string filename = entry.path().filename().string();
        s_plugins_set.insert(filename);

        const PluginMetadata metadata = parsePluginManifest(entry.path());
        const auto autoloadIt = metadata.find("auto-load");
        if (autoloadIt == metadata.end())
            continue;

        std::set<std::string> dependencies;
        for (const std::string& dependencyLine : autoloadIt->second) {
            std::stringstream stream(dependencyLine);
            std::string dependency;
            while (std::getline(stream, dependency, ';')) {
                dependency = trimMetadataLine(dependency);
                if (!dependency.empty())
                    dependencies.insert(dependency);
            }
        }

        s_autoload_set.insert(filename);
        s_autoload_pending_dependencies[filename] = std::move(dependencies);
    }
}

std::string PluginRepository::getBinaryDir() {
   char buf[PATH_MAX];
   ssize_t len = ::readlink("/proc/self/exe", buf, sizeof(buf)-1);
   if (len == -1) return "";
   buf[len] = '\0';
   std::string exe_path(buf);
   return exe_path.substr(0, exe_path.find_last_of('/')); // directory
}

static int callback_init(struct dl_phdr_info *info, size_t , void * ) {
    if (!info->dlpi_name) return 1;

    std::string path(info->dlpi_name);
    std::string lib_name = os_independent_plugin_name(path);
    if (lib_name=="assist_core") {
        s_plugin_dir = path.substr(0, path.find_last_of('/')); // directory
        return 1;
    }

    return 0;
}

static int initModule() {
//    // Compute plugin directory relative to binary
//    char abs_path[PATH_MAX];
//    std::string plugin_dir = getBinaryDir() + "/../lib";
//    if (realpath(plugin_dir.c_str(), abs_path)) {
//        s_plugin_dir = abs_path; // canonical absolute path
//    } else {
//        std::cerr << "[PLUGIN ERROR] Could not resolve plugin directory: " << plugin_dir << std::endl;
//        s_plugin_dir = plugin_dir; // fallback
//    }

    dl_iterate_phdr(callback_init, NULL); // associate library name to creator functions;

    // Plugin manifests are the single registry for plugin and autoload state.
    parse_plugin_set();

//    std::cout << "[PLUGIN] Initialization done. Plugin dir: " << s_plugin_dir << std::endl;
//    PluginRepository::update_libraries();
//    autoload();

    return 0;
}

static int findPath = initModule();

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

} // namespace assist::core::helper
