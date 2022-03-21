#include <sofa/helper/system/FileRepository.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdio.h>
#include <iostream>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>

namespace sofa {

namespace helper {

namespace system {

//static std::set<std::string> m_path;
static std::vector<std::string> s_plugins;
static std::string s_scenePath;

std::string FileRepository::getApplicationDirPath() {
    /// Get the full path of the current process. The given filename should be the value of argv[0].
    char path[1024];
    memset(path,0,sizeof(path));
    if (readlink("/proc/self/exe",path,sizeof(path)-1) == -1)
      std::cerr <<"Error: can't read the contents of the link." << std::endl;
    if (path[0])
        return std::filesystem::weakly_canonical(std::string(path)+"/../../");
    else
        std::cout << "ERROR: can't get current process path..." << std::endl;
    return "";
}

static bool alreadyLoaded(std::string plugin) {
    for (unsigned i=0;i<s_plugins.size();i++) {
        if (s_plugins[i] == plugin) return true;
    }
    return false;
}

bool FileRepository::load_plugin_filename(std::string fileName) {
    std::string absolute;
    std::string relative;
    if (std::filesystem::path(fileName).is_absolute()) {
        relative = std::filesystem::relative(fileName,getApplicationDirPath());
        absolute = fileName;
    } else {
        relative = fileName;
        absolute = getApplicationDirPath() + fileName;
    }

    if (alreadyLoaded(relative)) {
        std::cerr << "Error the plugin " << fileName << " is already loaded" << std::endl;
        return false;
    }

    void * handle = dlopen(absolute.c_str(), RTLD_NOW |RTLD_NOLOAD);
    if (handle != NULL) return false;//library already loaded

    handle = dlopen(absolute.c_str(), RTLD_GLOBAL|RTLD_NOW);
    if (handle == NULL) {
        std::cerr << "ERROR loading " << absolute << std::endl;
        std::cerr << dlerror() << std::endl;
        return false;
    }

    s_plugins.push_back(relative.c_str());
    return true;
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

//void FileRepository::addLastPath(std::string fn) {
//    m_path.insert(fn);
//}

//std::string FileRepository::getFile(const std::string & fn) {
//    return getFullPath(fn);
//}

const std::vector<std::string> & FileRepository::getLoadedPlugins() {
    return s_plugins;
}

FileRepository DataRepository;

}

}

}
