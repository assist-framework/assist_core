#pragma once

#include <string>
#include <vector>

namespace assist::core::helper {

class FileRepository {
public:

    static std::string getParentDirectory(const std::string & fn);

    static bool isDirectory(const std::string & fn);

    static void listDirectory(const std::string & fn,std::vector<std::string> & list);

    static std::string getFullPath(const std::string & fn);

    static std::string getRelativePath(const std::string & fn);

    static void setScenePath(const std::string path);

    static std::string getScenePath();

    static bool exists(std::string fn);

    static std::string fileName_NoExt(const std::string & fn);

    static std::string preparePath(const std::string & fn);
};

}
