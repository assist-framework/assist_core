#pragma once

#include <ros2/flow/DataFileName.h>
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
        out << DataRepository.getRelativePath(d.m_path);
        return out;
    }

    Filename() {}

    Filename(std::string str) {
        m_path = DataRepository.getFullPath(str);
    }

    operator const std::string() const {
        return m_path;
    }

    const char * c_str() const {
        return m_path.c_str();
    }

    bool empty() const {
        return m_path.empty();
    }

    void setPath(const std::string & p) {
        m_path = DataRepository.getFullPath(p);
    }

    std::string getPath() const {
        return m_path;
    }

    std::string getRelativePath() const {
        return DataRepository.getRelativePath(m_path);
    }

protected:
    std::string m_path;
};

//class DataFileName : public Data<InternalFilename> {
//public:

//    DataFileName(const InitData & init) : Data<InternalFilename>(init) {}

//    friend std::istream& operator >> ( std::istream& in, DataFileName & d) {
//        std::string read;
//        in >> read;
//        d.setValue(read);
//        return in;
//    }

//    /// Write to an output stream
//    friend std::ostream& operator << ( std::ostream& out, const DataFileName & d) {
//        out << d.m_internal.getRelativePath();
//        return out;
//    }

//    void setValue(std::string v) {
//        m_internal.setPath(v);
//    }

//    virtual const char * getWidget() {
//        return typeid(DataFileName).name();
//    }

//    std::string getFullPath() const {
//        return m_internal.getPath();
//    }

//protected:
//    InternalFilename m_internal;

//};

}
