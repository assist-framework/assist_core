#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>

namespace sofa {

namespace helper {

namespace system {

class FileRepository {
public:

    std::string getParentDirectory(const std::string & fn);

    bool isDirectory(const std::string & fn);

    void listDirectory(const std::string & fn,std::vector<std::string> & list);

    std::string getFullPath(const std::string & fn);

    std::string getRelativePath(const std::string & fn);

    void setScenePath(const std::string path);

    std::string getScenePath();

    void addLastPath(std::string fn);

    std::string getFile(const std::string & fn);

    std::string getApplicationDirPath();

    bool load_plugin_filename(std::string fileName);

    const std::vector<std::string> & getLoadedPlugins();

};

extern FileRepository DataRepository;

}

}

}
