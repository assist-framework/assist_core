#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>

namespace ros2::flow::helper {

class FileRepository {
public:

    static std::string getParentDirectory(const std::string & fn);

    static bool isDirectory(const std::string & fn);

    static void listDirectory(const std::string & fn,std::vector<std::string> & list);

    static std::string getFullPath(const std::string & fn);

    static std::string getRelativePath(const std::string & fn);

    static void setScenePath(const std::string path);

    static std::string getScenePath();

    static std::string getApplicationDirPath();

    static bool load_plugin_filename(std::string fileName);

    static const std::set<std::string> & getLoadedPlugins();

};

}
