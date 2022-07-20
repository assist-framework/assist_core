#include <ros2/flow/helper/FileRepository.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <unistd.h>
#include <string.h>
#include <ros2/flow/Context.h>

namespace ros2::flow::helper {

static std::vector<std::string> s_pathDirs;
static std::string s_scenePath;

std::string FileRepository::getApplicationDirPath() {
    /// Get the full path of the current process. The given filename should be the value of argv[0].
    char path[1024];
    memset(path,0,sizeof(path));
    if (readlink("/proc/self/exe",path,sizeof(path)-1) == -1)
      std::cerr <<"Error: can't read the contents of the link." << std::endl;
    if (path[0])
        return std::filesystem::weakly_canonical(path).parent_path();
    else
        std::cout << "ERROR: can't get current process path..." << std::endl;
    return "";
}

std::string FileRepository::getParentDirectory(const std::string & fn) {
    if (fn.empty()) return std::string("");

    std::filesystem::path target_file_name(fn);
    return target_file_name.parent_path();
}

bool FileRepository::isDirectory(const std::string & fn) {
    return std::filesystem::is_directory(fn);
}

void FileRepository::listDirectory(const std::string & fn,std::vector<std::string> & list) {
    for (const auto & entry : std::filesystem::directory_iterator(fn))
        list.push_back(entry.path());
}

std::string FileRepository::getFullPath(const std::string & fn) {
    if (fn.empty()) return std::string("");

    if (exists(fn)) return std::filesystem::absolute(fn);

    for (auto it = s_pathDirs.cbegin();it != s_pathDirs.cend();it++) {
        std::filesystem::path path_search(*it + "/" + fn);
        if (exists(path_search)) return std::filesystem::absolute(path_search);
    }

    std::string path_scene = std::filesystem::path(s_scenePath).parent_path().append(fn);
    if (exists(path_scene)) return std::filesystem::absolute(path_scene);

    std::filesystem::path path_app(getApplicationDirPath() + "/" + fn);
    if (exists(path_app)) return std::filesystem::absolute(path_app);

    return std::string("");
}

std::string FileRepository::getRelativePath(const std::string & fn) {
    if (s_scenePath.empty()) return fn;
    if (fn.empty()) return fn;

    std::filesystem::path scene_path(s_scenePath);

    std::string fp = getFullPath(fn);
    return std::filesystem::relative(fp, scene_path.parent_path());
}

void FileRepository::setScenePath(const std::string fn) {
    s_scenePath = getFullPath(fn);

    Context::getRootContext()->notifySceneChanged(s_scenePath);
}

std::string FileRepository::getScenePath() {
    return s_scenePath;
}

bool FileRepository::exists(std::string fn) {
    return std::filesystem::exists(fn);
}

}

