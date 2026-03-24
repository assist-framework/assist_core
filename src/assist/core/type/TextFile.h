#pragma once

#include <assist/core/model/links/Params.h>
#include <assist/core/type/FileName.h>
#include <string>
#include <fstream>
#include <streambuf>

namespace assist::core {

class TextFile : public ParamsContainer {
public:

    static const char* getDescription() { return "Text file representation for file content"; }

    Params<Filename> p_filename;

    friend std::istream& operator >> ( std::istream& in, TextFile & d) {
        std::string filename;
        in >> filename;
        d.p_filename.beginEdit().setPath(filename);
        d.p_filename.endEdit();
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const TextFile & d) {
        out << d.p_filename.getValue().getRelativePath();
        return out;
    }

    TextFile()
    : p_filename(_init("filename","file to load"))
    , m_modified(false)
    , m_loaded(false)
    {}

    TextFile(const TextFile& other)
    : p_filename(_init("filename","file to load")),
      m_file_content(other.m_file_content),
      m_modified(other.m_modified),
      m_loaded(other.m_loaded)
    {
        // If ParamsContainer needs special handling, do it here
    }

//    virtual ~TextFile() {
//        delete p_filename;
//    }

//    friend inline void operator<<(const core::DataEvent_Create & init,TextFile & v) {
//        v.p_filename->addCallback([&](){
//            v.readFile(v.p_filename->getValue().getPath().c_str());
//        });
//    }


    std::string getPath() const {
        return p_filename.getValue().getPath();
    }

    void setPath(const char * path) {
        p_filename.beginEdit().setPath(path);
        p_filename.endEdit();
    }

    const std::string & getText() const {
        return m_file_content;
    }

    bool isLoaded() const {
        return m_loaded;
    }

    inline void setText(const std::string & str) {
        m_file_content = str;
        m_modified = true;
    }

    void reload() {
        readFile(p_filename.getValue().getPath().c_str());
    }

    TextFile & operator=(const TextFile & ) {
        return *this;
    }

private:
    std::string m_file_content;
    bool m_modified;
    bool m_loaded;

    bool readFile(const char * fn) {
        m_file_content.clear();
        m_loaded=false;
        m_modified = false;

        std::ifstream file(fn);
        if (file.is_open()) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            m_file_content = buffer.str();
            m_loaded = true;
            return true;
        }

        return false;
    }

};

}
