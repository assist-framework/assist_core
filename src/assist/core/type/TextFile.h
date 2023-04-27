#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/type/FileName.h>
#include <assist/core/model/links/Params.h>
#include <string>
#include <fstream>
#include <streambuf>

namespace assist::core {

class TextFile : public ParametricContainer {
public:

    Params<Filename> p_filename;

    friend std::istream& operator >> ( std::istream& in, TextFile & d) {
        in >> d.p_filename.beginEdit();
        d.p_filename.endEdit();
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const TextFile & d) {
        out << d.p_filename.getValue();
        return out;
    }

    TextFile()
    : p_filename(initParams(&p_filename,"filename","file to load")){}

    std::string getPath() const {
        return p_filename.getValue().getPath();
    }

    void setPath(const char * path) {
        if (readFile(path)) {
            p_filename.beginEdit().setPath(path);
            p_filename.endEdit();
        }
    }

    const std::string & getText() const {
        return m_file;
    }

    bool isLoaded() const {
        return m_loaded;
    }


private:
    std::string m_file;
    bool m_loaded;


    bool readFile(const char * fn) {
        m_file.clear();
        m_loaded=false;

        std::ifstream file(fn);
        if (file.is_open()) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            m_file = buffer.str();
            m_loaded = true;
            return true;
        }

        return false;
    }

};

}
