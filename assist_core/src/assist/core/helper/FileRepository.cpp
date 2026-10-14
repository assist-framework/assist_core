#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <stdlib.h>
#include <filesystem>
#include <mutex>
#include <algorithm>

namespace assist::core::helper {

static std::string s_scenePath;
static std::string s_sceneDescription;

namespace {
struct SearchRoot {
    std::filesystem::path directory;
    std::string mountPoint;
};

std::vector<SearchRoot> & searchRoots() {
    static std::vector<SearchRoot> roots;
    return roots;
}

std::mutex & searchRootsMutex() {
    static std::mutex mutex;
    return mutex;
}

std::vector<SearchRoot> registeredRoots() {
    std::lock_guard<std::mutex> lock(searchRootsMutex());
    return searchRoots();
}

bool mountedPath(const std::filesystem::path & path, const SearchRoot & root,
                 std::filesystem::path & relative) {
    if (root.mountPoint.empty() || path.is_absolute()) return false;
    auto first = path.begin();
    if (first == path.end() || first->string() != root.mountPoint) return false;
    relative.clear();
    for (++first; first != path.end(); ++first) relative /= *first;
    return !relative.empty();
}

// Restrict the virtual prefix to a path inside its registered directory.
bool safeRelative(const std::filesystem::path & path) {
    if (path.empty() || path.is_absolute()) return false;
    for (const auto & part : path.lexically_normal())
        if (part == "..") return false;
    return true;
}

std::string fromSearchRoots(const std::filesystem::path & requested,
                            bool virtualOnly) {
    if (requested.is_absolute()) return {};
    for (const auto & root : registeredRoots()) {
        std::filesystem::path suffix;
        const bool isVirtual = mountedPath(requested, root, suffix);
        if (virtualOnly != isVirtual) continue;
        if (!isVirtual) suffix = requested;
        if (!safeRelative(suffix)) continue;

        std::error_code ec;
        const auto candidate = root.directory / suffix;
        if (!std::filesystem::exists(candidate, ec) || ec) continue;
        const auto resolved = std::filesystem::canonical(candidate, ec);
        if (!ec) return resolved.string();
    }
    return {};
}

bool isMountedPath(const std::filesystem::path & requested) {
    for (const auto & root : registeredRoots()) {
        std::filesystem::path suffix;
        if (mountedPath(requested, root, suffix) && safeRelative(suffix))
            return true;
    }
    return false;
}
} // namespace

std::vector<std::string> FileRepository::getSearchPaths() {
    // Ensure auto-loaded asset plugins have registered their roots even when
    // a downstream library (e.g. SOFA) asks before the first Assist lookup.
    PluginRepository::update_libraries();
    std::vector<std::string> paths;
    for (const auto & root : registeredRoots()) {
        const auto candidate = root.directory.string();
        if (std::find(paths.begin(), paths.end(), candidate) == paths.end())
            paths.push_back(candidate);
    }
    return paths;
}

void FileRepository::addSearchPath(const std::string & directory,
                                   const std::string & mountPoint) {
    if (directory.empty()) return;
    if (!mountPoint.empty()) {
        const std::filesystem::path prefix(mountPoint);
        if (prefix.is_absolute() || prefix.has_parent_path() ||
            mountPoint == "." || mountPoint == "..") return;
    }
    std::error_code ec;
    const auto root = std::filesystem::canonical(directory, ec);
    if (ec || !std::filesystem::is_directory(root)) return;

    std::lock_guard<std::mutex> lock(searchRootsMutex());
    auto & roots = searchRoots();
    const auto match = [&](const SearchRoot & entry) {
        return entry.directory == root && entry.mountPoint == mountPoint;
    };
    if (std::find_if(roots.begin(), roots.end(), match) == roots.end())
        roots.push_back({root, mountPoint});
}


std::string FileRepository::fileName_NoExt(const std::string & fn) {
    std::filesystem::path path(fn);
    return path.filename().stem().string();
}

std::string FileRepository::fileName_ext(const std::string & fn) {
    std::filesystem::path path(fn);
    return path.filename().extension().string();
}

std::string FileRepository::fileName(const std::string & fn) {
    std::filesystem::path path(fn);
    return path.filename().string();
}

std::string FileRepository::getParentDirectory(const std::string & fn) {
    if (fn.empty()) return std::string("");

    std::filesystem::path target_file_name(fn);
    return target_file_name.parent_path().string();
}

bool FileRepository::isDirectory(const std::string & fn) {
    return std::filesystem::is_directory(fn);
}

void FileRepository::listDirectory(const std::string & fn,std::vector<std::string> & list) {
    for (const auto & entry : std::filesystem::directory_iterator(fn))
        list.push_back(entry.path().string());
}

std::string FileRepository::getFullPath(const std::string & fn) {
    if (fn.empty()) return {};

    // The manifest-driven auto-load pass must have a chance to mount asset
    // roots before resolving the first scene resource.
    PluginRepository::update_libraries();

    const std::filesystem::path requested(fn);
    const std::string virtualPath = fromSearchRoots(requested, true);
    if (!virtualPath.empty()) return virtualPath;

    if (exists(fn)) return std::filesystem::absolute(fn).string();

    const std::string path_scene =
        (std::filesystem::path(s_scenePath).parent_path() / requested).string();
    if (exists(path_scene)) return std::filesystem::canonical(path_scene).string();

    const std::string binaryDir = PluginRepository::getBinaryDir();
    if (!binaryDir.empty()) {
        const auto candidate = std::filesystem::path(binaryDir) / requested;
        if (exists(candidate.string())) return std::filesystem::canonical(candidate).string();
    }

    // Legacy unprefixed filenames still work, but scene-relative lookup wins.
    return fromSearchRoots(requested, false);
}


std::string FileRepository::getRelativePathFromScene(const std::string & fn) {
    if (s_scenePath.empty()) return fn;
    if (fn.empty()) return fn;

    // Preserve stable virtual names in the saved model (do not turn them into
    // scene-relative paths that break when the scene moves).
    if (isMountedPath(std::filesystem::path(fn))) return fn;

    std::string fp = getFullPath(fn);
    if (fp.empty()) return fn;

    std::filesystem::path scene_path(s_scenePath);
    return std::filesystem::relative(fp, scene_path.parent_path()).string();
}

std::string FileRepository::getRelativePath(const std::string & a,const std::string & b) {
    return std::filesystem::relative(a,b).string();
}


void FileRepository::setScenePath(const std::string fn) {
    s_scenePath = getFullPath(fn);
}

std::string FileRepository::getScenePath() {
    return s_scenePath;
}

void FileRepository::setSceneDescription(const std::string& description) {
    s_sceneDescription = description;
}

std::string FileRepository::getSceneDescription() {
    return s_sceneDescription;
}

bool FileRepository::exists(std::string fn) {
    return std::filesystem::exists(fn);
}

}

