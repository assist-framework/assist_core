#pragma once

#include <string>
#include <vector>

namespace assist::core::helper {

class FileRepository {
public:

    static std::string getParentDirectory(const std::string & fn);

    static bool isDirectory(const std::string & fn);

    static void listDirectory(const std::string & fn,std::vector<std::string> & list);

    // Register a directory of reusable files. When mountPoint is provided,
    // both "mountPoint/path" and "path" resolve below directory.
    // A virtual mount remains independent from the current scene's location.
    static void addSearchPath(const std::string & directory,
                              const std::string & mountPoint = "");

    // Snapshot of all physical registered asset/data directories. Allows
    // adapters such as SOFA's DataRepository to reuse autoloaded search roots.
    static std::vector<std::string> getSearchPaths();

    static std::string getFullPath(const std::string & fn);

    static std::string getRelativePathFromScene(const std::string & fn);

    static std::string getRelativePath(const std::string & a,const std::string & b);

    static void setScenePath(const std::string path);

    static std::string getScenePath();

    // Original optional TS scene preamble, stored with the active scene path.
    static void setSceneDescription(const std::string& description);
    static std::string getSceneDescription();

    static bool exists(std::string fn);

    static std::string fileName_NoExt(const std::string & fn);

    static std::string fileName_ext(const std::string & fn);

    static std::string fileName(const std::string & fn);
};

}
