#include <ros2/flow/helper/FileRepository.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <unistd.h>
#include <string.h>

namespace ros2::flow::helper {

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

    std::filesystem::path path(fn);
    if (path.is_absolute()) return path;

//    for (auto it = m_path.cbegin();it != m_path.cend();it++) {
//        std::filesystem::path path_search(getParentDirectory(*it) + "/" + fn);
//        if (path_search.is_absolute()) return path_search;
//    }

    std::filesystem::path path_scene(s_scenePath + "/" + fn);
    if (path_scene.is_absolute()) return path_scene;

    std::filesystem::path path_app(getApplicationDirPath() + "/" + fn);
    if (path_app.is_absolute()) return path_app;

    return std::string("");
}

std::string FileRepository::getRelativePath(const std::string & fn) {
    if (s_scenePath.empty()) return fn;
    if (fn.empty()) return fn;

    std::string fp = getFullPath(fn);
    return std::filesystem::relative(fp, s_scenePath);
}

void FileRepository::setScenePath(const std::string path) {
//    m_path.insert(path);
    s_scenePath = path;
}

std::string FileRepository::getScenePath() {
    return s_scenePath;
}

bool FileRepository::exists(std::string fn) {
    return std::filesystem::exists(fn);
}

}

