#pragma once

#include <sofa/core/objectmodel/DataFileName.h>
#include <sofa/helper/system/FileRepository.h>

namespace sofa {

namespace core {

namespace objectmodel {

class InternalFilename {
public:

    friend std::istream& operator >> ( std::istream& in, InternalFilename & d) {
        std::string read;
        in >> read;
        d.setPath(read);
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const InternalFilename & d) {
        out << helper::system::DataRepository.getRelativePath(d.m_path);
        return out;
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
        m_path = helper::system::DataRepository.getFullPath(p);
    }

    std::string getPath() const {
        return m_path;
    }

    std::string getRelativePath() const {
        return helper::system::DataRepository.getRelativePath(m_path);
    }

protected:
    std::string m_path;
};

class DataFileName : public Data<InternalFilename> {
public:

    DataFileName(const InitData & init) : Data<InternalFilename>(init) {}

    friend std::istream& operator >> ( std::istream& in, DataFileName & d) {
        std::string read;
        in >> read;
        d.setValue(read);
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const DataFileName & d) {
        out << d.m_internal.getRelativePath();
        return out;
    }

    void setValue(std::string v) {
        m_internal.setPath(v);
    }

    virtual const char * getWidget() {
        return typeid(DataFileName).name();
    }

    std::string getFullPath() const {
        return m_internal.getPath();
    }

protected:
    InternalFilename m_internal;

};

}

}

}
