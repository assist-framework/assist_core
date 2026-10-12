#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <stdlib.h>
#include <filesystem>

namespace assist::core::helper {

//static std::vector<std::string> s_pathDirs;
static std::string s_scenePath;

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
    if (fn.empty()) return std::string("");

    if (exists(fn)) return std::filesystem::absolute(fn).string();

//    for (auto it = s_pathDirs.cbegin();it != s_pathDirs.cend();it++) {
//        std::filesystem::path path_search(*it + "/" + fn);
//        if (exists(path_search)) return std::filesystem::absolute(path_search);
//    }

    std::string path_scene = std::filesystem::path(s_scenePath).parent_path().append(fn).string();
    if (exists(path_scene)) return std::filesystem::canonical(path_scene).string();

    // Resolve beside the running executable through the platform-independent
    // Assist API; the OS-specific lookup stays in PluginRepository's .cpp.
    const std::string binaryDir = PluginRepository::getBinaryDir();
    if (!binaryDir.empty()) {
        const auto candidate = std::filesystem::path(binaryDir) / fn;
        if (exists(candidate.string())) return std::filesystem::canonical(candidate).string();
    }
    

    return std::string("");
}

std::string FileRepository::getRelativePathFromScene(const std::string & fn) {
    if (s_scenePath.empty()) return fn;
    if (fn.empty()) return fn;

    std::string fp = getFullPath(fn);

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

bool FileRepository::exists(std::string fn) {
    return std::filesystem::exists(fn);
}

}

