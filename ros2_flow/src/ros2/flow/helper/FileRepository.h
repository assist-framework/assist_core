#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>

namespace ros2 {

namespace flow {

class FileRepository {
public:

    std::string getParentDirectory(const std::string & fn);

    bool isDirectory(const std::string & fn);

    void listDirectory(const std::string & fn,std::vector<std::string> & list);

    std::string getFullPath(const std::string & fn);

    std::string getRelativePath(const std::string & fn);

    void setScenePath(const std::string path);

    std::string getScenePath();

    std::string getApplicationDirPath();

    bool load_plugin_filename(std::string fileName);

    const std::set<std::string> & getLoadedPlugins();

};

}

extern flow::FileRepository DataRepository;

}
