#pragma once

#include <assist/core/helper/FileRepository.h>

namespace assist::core {

class Filename {
public:

    static const char* getDescription() { return "Reference to a file, stored relative to the current workflow when possible."; }

    friend std::istream& operator >> ( std::istream& in, Filename & d) {
        std::string read;
        in >> read;
        if (read.empty()) return in;

        std::string full_path = helper::FileRepository::getFullPath(read);
        if (full_path.empty()) std::cerr << "[File] Cannot resolve file path: " << read << std::endl;
        d.m_path = full_path;
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const Filename & d) {
        out << helper::FileRepository::getRelativePathFromScene(d.m_path);
        return out;
    }

    Filename()
        : m_path(std::string("")){}

    Filename(std::string str) {
        m_path = helper::FileRepository::getFullPath(str);
    }

    operator const std::string() const {
        return helper::FileRepository::getFullPath(m_path);
    }

    const char * c_str() const {
        return m_path.c_str();
    }

    bool empty() const {
        return m_path.empty();
    }

    void setPath(const std::string & p) {
        m_path = helper::FileRepository::getFullPath(p);
    }

    std::string getPath() const {
        return m_path;
    }

    std::string getRelativePath() const {
        return helper::FileRepository::getRelativePathFromScene(m_path);
    }

    const std::string & getFullPath() const {
        return m_path;
    }

protected:
    std::string m_path;
};

}
