#pragma once

#include <ros2/flow/data/DataFileName.h>
#include <ros2/flow/helper/FileRepository.h>

namespace ros2::flow {

class Filename {
public:

    friend std::istream& operator >> ( std::istream& in, Filename & d) {
        std::string read;
        in >> read;
        d.setPath(read);
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const Filename & d) {
        out << helper::FileRepository::getRelativePath(d.m_path);
        return out;
    }

    Filename() {}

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
        return helper::FileRepository::getRelativePath(m_path);
    }

protected:
    std::string m_path;
};

}
