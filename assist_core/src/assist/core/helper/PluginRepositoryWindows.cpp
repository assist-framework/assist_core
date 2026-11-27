#include <assist/core/helper/PluginRepository.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <windows.h>
#include <psapi.h>

// Win32 is intentionally confined to this implementation; the public
// PluginRepository API does not expose an HMODULE or a Windows header.
namespace assist::core::helper {
namespace {

struct LibraryInfo {
    std::string path;
    std::string name;
    bool isPlugin = false;
    bool isAutoload = false;
    bool isInternal = false;
};

PluginMetadataMap s_pluginMetadata;
bool s_metadataInitialized = false;
std::string s_lib_dir;
std::filesystem::path s_runtime_lib_dir;
std::filesystem::path s_plugin_metadata_dir;
std::filesystem::path s_runtime_plugin_dir;
std::filesystem::path s_legacy_bin_dir;
std::set<std::string> s_plugins_set;
std::set<std::string> s_autoload_set;
std::map<std::string, std::set<std::string>> s_autoload_pending_dependencies;
std::map<HMODULE, LibraryInfo> s_loaded_libs;
bool s_initialized = false;
bool s_autoloading = false;

std::string trim(std::string value)
{
    const auto nonSpace = [](unsigned char c) { return !std::isspace(c); };
    value.erase(value.begin(), std::find_if(value.begin(), value.end(), nonSpace));
    value.erase(std::find_if(value.rbegin(), value.rend(), nonSpace).base(), value.end());
    return value;
}

std::string utf8(const std::filesystem::path& path)
{
    const auto bytes = path.u8string();
    return std::string(bytes.begin(), bytes.end());
}

std::filesystem::path nativePath(const std::string& value)
{
    return std::filesystem::path(
        std::u8string(reinterpret_cast<const char8_t*>(value.data()), value.size()));
}

PluginMetadata parseManifest(const std::filesystem::path& path)
{
    PluginMetadata metadata;
    std::ifstream input(path);
    if (!input)
        return metadata;

    std::string section;
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const auto value = trim(line);
        if (value.empty() || value.front() == '#' || value.front() == ';')
            continue;
        if (value.front() == '[' && value.back() == ']' && value.size() >= 2) {
            section = trim(value.substr(1, value.size() - 2));
            if (!section.empty())
                metadata.try_emplace(section);
        } else if (!section.empty()) {
            metadata[section].push_back(value);
        }
    }
    return metadata;
}

std::wstring moduleFilename(HMODULE module)
{
    std::vector<wchar_t> buffer(MAX_PATH);
    for (;;) {
        const DWORD length = GetModuleFileNameW(module, buffer.data(),
                                                static_cast<DWORD>(buffer.size()));
        if (length == 0)
            return {};
        if (length < buffer.size())
            return std::wstring(buffer.data(), length);
        if (buffer.size() >= 32768)
            return {};
        buffer.resize(buffer.size() * 2);
    }
}

std::string modulePath(HMODULE module)
{
    const auto path = moduleFilename(module);
    return path.empty() ? std::string{} : utf8(std::filesystem::path(path));
}

std::string nameOf(const std::string& file)
{
    std::string name = utf8(nativePath(file).filename());
    const auto extension = name.find_last_of('.');
    if (extension != std::string::npos) {
        std::string suffix = name.substr(extension);
        std::transform(suffix.begin(), suffix.end(), suffix.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (suffix == ".dll" || suffix == ".so" || suffix == ".dylib" || suffix == ".a")
            name.erase(extension);
    }
    if (name.rfind("lib", 0) == 0)
        name.erase(0, 3);
    return name;
}

std::filesystem::path libraryPath(
    std::initializer_list<std::filesystem::path> directories, const std::string& plugin)
{
    const auto plain = nativePath(plugin + ".dll");
    const auto prefixed = nativePath("lib" + plugin + ".dll");
    for (const auto& directory : directories) {
        if (directory.empty())
            continue;
        if (std::filesystem::exists(directory / plain))
            return directory / plain;
        if (std::filesystem::exists(directory / prefixed))
            return directory / prefixed;
    }
    return *directories.begin() / plain;
}

std::filesystem::path installedLibraryPath(const std::string& plugin)
{
    return libraryPath({s_runtime_plugin_dir, s_runtime_lib_dir,
                        nativePath(s_lib_dir), s_legacy_bin_dir}, plugin);
}

bool isLibraryFile(const std::filesystem::path& file)
{
    auto extension = file.extension().native();
    for (wchar_t& chr : extension)
        if (chr >= L'A' && chr <= L'Z')
            chr = chr - L'A' + L'a';
    return extension == L".dll" || extension == L".lib" || extension == L".pdb";
}

std::vector<HMODULE> loadedModules()
{
    std::vector<HMODULE> modules(128);
    DWORD required = 0;
    for (;;) {
        if (!EnumProcessModules(GetCurrentProcess(), modules.data(),
                                static_cast<DWORD>(modules.size() * sizeof(HMODULE)),
                                &required))
            return {};
        if (required <= modules.size() * sizeof(HMODULE)) {
            modules.resize(required / sizeof(HMODULE));
            return modules;
        }
        modules.resize(required / sizeof(HMODULE) + 16);
    }
}

void parsePluginSet()
{
    const auto& directory = s_plugin_metadata_dir;
    std::error_code ec;
    if (!std::filesystem::is_directory(directory, ec)) {
        std::cerr << "[PLUGIN ERROR] Plugin directory does not exist: "
                  << utf8(directory) << '\n';
        return;
    }

    for (const auto& entry : std::filesystem::directory_iterator(directory, ec)) {
        if (!entry.is_regular_file() || isLibraryFile(entry.path()))
            continue;
        const std::string name = utf8(entry.path().filename());
        s_plugins_set.insert(name);
        const auto metadata = parseManifest(entry.path());
        const auto it = metadata.find("auto-load");
        if (it == metadata.end())
            continue;

        std::set<std::string> dependencies;
        for (const std::string& line : it->second) {
            std::stringstream stream(line);
            std::string item;
            while (std::getline(stream, item, ';')) {
                item = trim(item);
                if (!item.empty())
                    dependencies.insert(item);
            }
        }
        s_autoload_set.insert(name);
        s_autoload_pending_dependencies[name] = std::move(dependencies);
    }
    if (ec)
        std::cerr << "[PLUGIN ERROR] Cannot scan " << utf8(directory)
                  << ": " << ec.message() << '\n';
}

void initialize()
{
    if (s_initialized)
        return;
    s_initialized = true;

    HMODULE self = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                           GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&s_lib_dir), &self))
        return;

    const auto selfDir = std::filesystem::path(moduleFilename(self)).parent_path();
    auto publicBin = selfDir;
    std::filesystem::path configuration;
    if (selfDir.filename() == L"lib" && selfDir.parent_path().filename() == L"bin") {
        // Compatibility with the former launcher layout: bin/lib/assist_core.dll.
        publicBin = selfDir.parent_path();
    } else if (selfDir.parent_path().filename() == L"lib" &&
               selfDir.parent_path().parent_path().filename() == L"bin") {
        // Compatibility with bin/lib/<config>/assist_core.dll.
        publicBin = selfDir.parent_path().parent_path();
        configuration = selfDir.filename();
    } else if (selfDir.parent_path().filename() == L"bin") {
        // Multi-config layout: bin/<config>/assist_core.dll.
        publicBin = selfDir.parent_path();
        configuration = selfDir.filename();
    }

    s_lib_dir = utf8(selfDir);
    s_runtime_lib_dir = selfDir;
    s_legacy_bin_dir = publicBin;
    s_plugin_metadata_dir = publicBin / L"plugins";
    if (!std::filesystem::is_directory(s_plugin_metadata_dir)) {
        for (const auto& legacy : {selfDir / L"plugin", selfDir / L"plugins"}) {
            if (!legacy.empty() && std::filesystem::is_directory(legacy)) {
                s_plugin_metadata_dir = legacy;
                break;
            }
        }
    }
    s_runtime_plugin_dir = configuration.empty() ? s_plugin_metadata_dir
                                                  : s_plugin_metadata_dir / configuration;
    parsePluginSet();
}

void scanModules()
{
    // No dlopen-style hook exists on Windows: re-enumerate when queried.
    // Only newly seen module handles require registration.
    for (HMODULE module : loadedModules()) {
        if (s_loaded_libs.find(module) != s_loaded_libs.end())
            continue;
        const auto path = modulePath(module);
        if (path.empty())
            continue;

        LibraryInfo info;
        info.path = path;
        info.name = nameOf(path);
        info.isAutoload = s_autoload_set.count(info.name) != 0;
        info.isPlugin = !info.isAutoload && s_plugins_set.count(info.name) != 0;

        const auto parent = nativePath(path).parent_path().lexically_normal();
        info.isInternal = parent == s_runtime_lib_dir || parent == s_runtime_plugin_dir ||
                          (!s_legacy_bin_dir.empty() && parent == s_legacy_bin_dir);

        s_loaded_libs.emplace(module, std::move(info));
        for (auto& [name, pending] : s_autoload_pending_dependencies)
            pending.erase(nameOf(path));
    }
}

std::string windowsError()
{
    return "Win32 error " + std::to_string(GetLastError());
}

bool loadLibrary(const std::filesystem::path& file)
{
    const auto absolute = std::filesystem::absolute(file);
    const auto libDirectory = AddDllDirectory(s_runtime_lib_dir.c_str());
    const auto pluginDirectory = AddDllDirectory(s_runtime_plugin_dir.c_str());
    HMODULE module = LoadLibraryExW(absolute.c_str(), nullptr,
                                    LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if (!module && GetLastError() == ERROR_MOD_NOT_FOUND)
        module = LoadLibraryExW(absolute.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    const auto error = GetLastError();
    if (pluginDirectory)
        RemoveDllDirectory(pluginDirectory);
    if (libDirectory)
        RemoveDllDirectory(libDirectory);
    if (!module)
        SetLastError(error);
    if (!module) {
        std::cerr << "[PLUGIN ERROR] Cannot load " << utf8(absolute)
                  << ": " << windowsError() << '\n';
        return false;
    }
    scanModules();
    return true;
}

void autoload()
{
    if (s_autoloading)
        return;
    s_autoloading = true;

    for (;;) {
        std::vector<std::string> ready;
        for (const auto& [name, pending] : s_autoload_pending_dependencies)
            if (pending.empty())
                ready.push_back(name);
        if (ready.empty())
            break;

        for (const auto& name : ready)
            s_autoload_pending_dependencies.erase(name);

        for (const auto& name : ready) {
            const auto file = installedLibraryPath(name);
            if (!loadLibrary(file))
                std::cerr << "[AUTOLOAD ERROR] Failed to load " << name << '\n';
        }
        // Newly loaded dependencies may unlock another auto-load round.
        scanModules();
    }

    s_autoloading = false;
}

} // namespace

const std::string& PluginRepository::getLibDirPath()
{
    initialize();
    return s_lib_dir;
}

std::string PluginRepository::getPluginDirPath()
{
    initialize();
    return utf8(s_plugin_metadata_dir);
}

std::string PluginRepository::getBinaryDir()
{
    const auto executable = moduleFilename(nullptr);
    if (executable.empty())
        return {};
    const auto directory = std::filesystem::path(executable).parent_path();
    const auto parent = directory.parent_path();
    const bool privateExecutable = directory.filename() == L"exec" && parent.filename() == L"lib";
    const bool multiConfig = parent.filename() == L"exec" && parent.parent_path().filename() == L"lib";
    if (!privateExecutable && !multiConfig)
        return utf8(directory);

    const auto lib = multiConfig ? parent.parent_path() : parent;
    auto bin = lib.parent_path();
    if (!std::filesystem::is_directory(bin / L"plugins"))
        bin /= L"bin"; // Previous layout placed bin next to lib.
    return utf8(multiConfig ? bin / directory.filename() : bin);
}

void PluginRepository::update_libraries()
{
    initialize();
    scanModules();
    autoload();
}

void* PluginRepository::getHandle(const std::string& pluginName)
{
    update_libraries();
    for (const auto& [module, info] : s_loaded_libs)
        if (info.name == pluginName)
            return static_cast<void*>(module);
    return nullptr;
}

void PluginRepository::load_plugin(const std::string& fileName)
{
    initialize();
    const auto requested = nativePath(fileName);
    std::filesystem::path library;
    std::string name;

    const auto directory = requested.parent_path();
    const auto directoryName = directory.filename();
    if (!isLibraryFile(requested) && (directoryName == L"plugin" || directoryName == L"plugins")) {
        name = utf8(requested.filename());
        const auto fullDirectory = std::filesystem::absolute(directory).lexically_normal();
        if (fullDirectory == s_plugin_metadata_dir)
            library = installedLibraryPath(name);
        else
            library = libraryPath({fullDirectory, fullDirectory.parent_path()}, name);
    } else if (!requested.is_absolute() && !requested.has_parent_path()) {
        name = nameOf(fileName);
        library = installedLibraryPath(name);
    } else {
        name = nameOf(fileName);
        library = requested;
    }

    if (getHandle(name))
        return;
    if (!std::filesystem::exists(library)) {
        std::cerr << "[PLUGIN ERROR] " << utf8(library) << " does not exist\n";
        return;
    }
    if (loadLibrary(library))
        update_libraries();
}

void PluginRepository::refreshMetadata()
{
    initialize();
    PluginMetadataMap refreshed;
    const auto& directory = s_plugin_metadata_dir;
    std::error_code ec;
    if (std::filesystem::is_directory(directory, ec)) {
        for (const auto& entry : std::filesystem::directory_iterator(directory, ec)) {
            if (!entry.is_regular_file() || isLibraryFile(entry.path()))
                continue;
            refreshed.emplace(utf8(entry.path().filename()), parseManifest(entry.path()));
        }
    }
    if (ec)
        std::cerr << "[PLUGIN METADATA] Cannot scan " << utf8(directory)
                  << ": " << ec.message() << '\n';
    s_pluginMetadata.swap(refreshed);
    s_metadataInitialized = true;
}

const PluginMetadataMap& PluginRepository::getPluginMetadata()
{
    if (!s_metadataInitialized)
        refreshMetadata();
    return s_pluginMetadata;
}

const PluginMetadata* PluginRepository::getPluginMetadata(const std::string& name)
{
    const auto& metadata = getPluginMetadata();
    const auto it = metadata.find(name);
    return it == metadata.end() ? nullptr : &it->second;
}

PluginMetadataSection PluginRepository::getPluginMetadataSection(
    const std::string& name, const std::string& section)
{
    const auto* metadata = getPluginMetadata(name);
    if (!metadata)
        return {};
    const auto it = metadata->find(section);
    return it == metadata->end() ? PluginMetadataSection{} : it->second;
}

void PluginRepository::getLoadedPlugins(std::set<std::string>& plugins)
{
    update_libraries();
    for (const auto& [module, info] : s_loaded_libs)
        if (info.isPlugin)
            plugins.insert(info.name);
}

void PluginRepository::getAutoLoadedPlugins(std::set<std::string>& plugins)
{
    update_libraries();
    for (const auto& [module, info] : s_loaded_libs)
        if (info.isAutoload)
            plugins.insert(info.name);
}

void PluginRepository::getInternalLibs(std::set<std::string>& libraries)
{
    update_libraries();
    for (const auto& [module, info] : s_loaded_libs)
        if (info.isInternal && !info.isPlugin && !info.isAutoload)
            libraries.insert(info.name);
}

void PluginRepository::getSystemLibs(std::set<std::string>& libraries)
{
    update_libraries();
    for (const auto& [module, info] : s_loaded_libs)
        if (!info.isInternal && !info.isPlugin && !info.isAutoload)
            libraries.insert(info.name);
}

std::string PluginRepository::getPluginName(const void* address)
{
    if (!address)
        return "Plugin not found";
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(address), &module))
        return "Plugin not found";
    return nameOf(modulePath(module));
}

} // namespace assist::core::helper
