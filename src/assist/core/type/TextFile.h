#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/type/FileName.h>
#include <assist/core/model/links/Params.h>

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
    : p_filename(initParams(&p_filename,"filename","file to load")){
//        p_filename.addCallback([=]{
//        });
//        std::cout << "CONSTRUCT VALUE IS : " << getParams().size() << std::endl;
    }

    std::string getPath() const {
        return p_filename.getValue().getPath();
    }

    void setPath(const char * path) {
        p_filename.beginEdit().setPath(path);
        p_filename.endEdit();
    }
};

}
