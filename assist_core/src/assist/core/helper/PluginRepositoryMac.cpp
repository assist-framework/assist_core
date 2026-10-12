#include <assist/core/helper/PluginRepository.h>

#include <mach-o/dyld.h>
#include <dlfcn.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace assist::core::helper {
namespace {

namespace fs = std::filesystem;

struct Library {
    std::string path;
    std::string name;
    bool plugin = false;
    bool autoload = false;
    bool internal = false;
};

std::string s_libraryDir;
bool s_initialized = false;
bool s_autoLoading = false;
bool s_metadataInitialized = false;
PluginMetadataMap s_metadata;
std::set<std::string> s_pluginNames;
std::set<std::string> s_autoNames;
std::map<std::string, std::set<std::string>> s_pending;
std::map<const mach_header*, Library> s_images;

std::string nameOf(const fs::path& path) {
    std::string name = path.filename().string();
    if (name.rfind("lib", 0) == 0) name.erase(0, 3);
    for (const char* ext : {".dylib", ".so", ".dll", ".a"}) {
        const auto at = name.find(ext);
        if (at != std::string::npos) {
            name.erase(at);
            break;
        }
    }
    return name;
}

std::string trim(std::string value) {
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), notSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), notSpace).base(), value.end());
    return value;
}

PluginMetadata parseManifest(const fs::path& path) {
    PluginMetadata result;
    std::ifstream input(path);
    std::string section, line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        if (line.size() >= 2 && line.front() == '[' && line.back() == ']') {
            section = trim(line.substr(1, line.size() - 2));
            if (!section.empty()) result.try_emplace(section);
        } else if (!section.empty()) {
            result[section].push_back(line);
        }
    }
    return result;
}

void scanImages() {
    for (uint32_t i = 0, n = _dyld_image_count(); i < n; ++i) {
        const auto* header = _dyld_get_image_header(i);
        const char* file = _dyld_get_image_name(i);
        if (!header || !file || s_images.count(header)) continue;
        Library info;
        info.path = file;
        info.name = nameOf(info.path);
        info.autoload = s_autoNames.count(info.name) != 0;
        info.plugin = !info.autoload && s_pluginNames.count(info.name) != 0;
        info.internal = !s_libraryDir.empty() &&
            fs::path(info.path).parent_path().lexically_normal() ==
            fs::path(s_libraryDir).lexically_normal();
        for (auto& [name, dependencies] : s_pending)
            dependencies.erase(info.name);
        s_images.emplace(header, std::move(info));
    }
}

void parsePluginMarkers() {
    s_pluginNames.clear();
    s_autoNames.clear();
    s_pending.clear();

    std::error_code ec;
    const auto dir = fs::path(s_libraryDir) / "plugins";
    if (!fs::is_directory(dir, ec)) return;
    for (const auto& file : fs::directory_iterator(dir, ec)) {
        if (!file.is_regular_file()) continue;
        const auto name = file.path().filename().string();
        s_pluginNames.insert(name);
        const auto manifest = parseManifest(file.path());
        const auto it = manifest.find("auto-load");
        if (it == manifest.end()) continue;
        s_autoNames.insert(name);
        std::set<std::string> dependencies;
        for (const auto& line : it->second) {
            std::istringstream stream(line);
            std::string entry;
            while (std::getline(stream, entry, ';')) {
                entry = trim(entry);
                if (!entry.empty()) dependencies.insert(entry);
            }
        }
        s_pending.emplace(name, std::move(dependencies));
    }
}

void initialize() {
    if (s_initialized) return;
    s_initialized = true;

    // An address in our own image resolves the containing assist_core.dylib,
    // without relying on the executable location or Linux /proc/self/exe.
    Dl_info info{};
    if (dladdr(&s_libraryDir, &info) != 0 && info.dli_fname)
        s_libraryDir = fs::path(info.dli_fname).parent_path().string();
    parsePluginMarkers();
    scanImages();
}

fs::path libraryFor(const fs::path& directory, const std::string& logicalName) {
    return directory / ("lib" + logicalName + ".dylib");
}

void autoload() {
    if (s_autoLoading) return;
    s_autoLoading = true;
    while (true) {
        std::vector<std::string> ready;
        for (const auto& [name, dependencies] : s_pending)
            if (dependencies.empty()) ready.push_back(name);
        if (ready.empty()) break;
        for (const auto& name : ready) s_pending.erase(name);
        for (const auto& name : ready) {
            const auto library = libraryFor(s_libraryDir, name);
            if (!dlopen(library.c_str(), RTLD_NOW | RTLD_GLOBAL))
                std::cerr << "[AUTOLOAD ERROR] " << library << ": "
                          << dlerror() << '\n';
        }
        scanImages();
    }
    s_autoLoading = false;
}

} // namespace

void PluginRepository::update_libraries() {
    initialize();
    scanImages();
    autoload();
}

void* PluginRepository::getHandle(const std::string& plugin) {
    update_libraries();
    for (const auto& [header, info] : s_images)
        if (info.name == plugin) return const_cast<mach_header*>(header);
    return nullptr;
}

const std::string& PluginRepository::getLibDirPath() {
    initialize();
    return s_libraryDir;
}

std::string PluginRepository::getPluginDirPath() {
    initialize();
    return (fs::path(s_libraryDir) / "plugins").string();
}

std::string PluginRepository::getBinaryDir() {
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    if (size == 0) return {};
    std::vector<char> path(size + 1);
    if (_NSGetExecutablePath(path.data(), &size) != 0) return {};
    return fs::absolute(fs::path(path.data())).parent_path().string();
}

void PluginRepository::load_plugin(const std::string& file) {
    initialize();
    const fs::path requested(file);
    const std::string logical = nameOf(requested);
    if (getHandle(logical)) return;

    fs::path path;
    if (requested.has_parent_path() && requested.parent_path().filename() == "plugins")
        path = libraryFor(requested.parent_path().parent_path(), logical);
    else if (!requested.is_absolute() && !requested.has_parent_path())
        path = libraryFor(s_libraryDir, logical);
    else
        path = requested;

    if (!fs::exists(path)) {
        std::cerr << "[PLUGIN ERROR] File does not exist: " << path << '\n';
        return;
    }
    if (!dlopen(path.c_str(), RTLD_NOW | RTLD_GLOBAL)) {
        std::cerr << "[PLUGIN ERROR] Cannot load " << path << ": "
                  << dlerror() << '\n';
        return;
    }
    scanImages();
    autoload();
}

void PluginRepository::refreshMetadata() {
    initialize();
    PluginMetadataMap refreshed;
    std::error_code ec;
    const auto dir = fs::path(s_libraryDir) / "plugins";
    if (fs::is_directory(dir, ec)) {
        for (const auto& entry : fs::directory_iterator(dir, ec)) {
            if (!entry.is_regular_file()) continue;
            refreshed.emplace(entry.path().filename().string(),
                              parseManifest(entry.path()));
        }
    }
    s_metadata.swap(refreshed);
    s_metadataInitialized = true;
}

const PluginMetadataMap& PluginRepository::getPluginMetadata() {
    if (!s_metadataInitialized) refreshMetadata();
    return s_metadata;
}

const PluginMetadata* PluginRepository::getPluginMetadata(const std::string& name) {
    const auto& all = getPluginMetadata();
    const auto it = all.find(name);
    return it == all.end() ? nullptr : &it->second;
}

PluginMetadataSection PluginRepository::getPluginMetadataSection(
    const std::string& pluginName, const std::string& section) {
    const auto* plugin = getPluginMetadata(pluginName);
    if (!plugin) return {};
    const auto it = plugin->find(section);
    return it == plugin->end() ? PluginMetadataSection{} : it->second;
}

std::string PluginRepository::getPluginName(const void* ptr) {
    if (!ptr) return {};
    Dl_info info{};
    return dladdr(ptr, &info) && info.dli_fname ? nameOf(info.dli_fname)
                                               : std::string{};
}

void PluginRepository::getLoadedPlugins(std::set<std::string>& out) {
    update_libraries();
    for (const auto& [header, info] : s_images)
        if (info.plugin) out.insert(info.name);
}

void PluginRepository::getAutoLoadedPlugins(std::set<std::string>& out) {
    update_libraries();
    for (const auto& [header, info] : s_images)
        if (info.autoload) out.insert(info.name);
}

void PluginRepository::getInternalLibs(std::set<std::string>& out) {
    update_libraries();
    for (const auto& [header, info] : s_images)
        if (info.internal) out.insert(info.name);
}

void PluginRepository::getSystemLibs(std::set<std::string>& out) {
    update_libraries();
    for (const auto& [header, info] : s_images)
        if (!info.plugin && !info.autoload && !info.internal)
            out.insert(info.name);
}

} // namespace assist::core::helper
