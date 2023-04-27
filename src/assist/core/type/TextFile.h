#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/type/FileName.h>
#include <assist/core/model/links/Params.h>

namespace assist::core {

class TextFile : public ParametricContainer {
public:

    Params<Filename> p_filename;

    friend std::istream& operator >> ( std::istream& in, TextFile & /*d*/) {
//			std::string read;
//			in >> read;
//			d.setPath(read);
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const TextFile & d) {
        out << "THE VALUE IS : " << d.getParams().size();
//        for (auto it=d.getParams().cbegin();it!=d.getParams().cend();it++)
//            std::cout << "- " << (*it)->getName() << std::endl;
//        out << d.p_filename.getValue().getPath();
        return out;
    }

    TextFile()
    : p_filename(initParams(&p_filename,"filename","file to load")){
//        p_filename.addCallback([=]{
//        });
//        std::cout << "CONSTRUCT VALUE IS : " << getParams().size() << std::endl;
    }

//    TextFile(std::string str) {
//        m_path = helper::FileRepository::getFullPath(str);
//    }

    std::string getPath() const {
        return " ";//p_filename.getValue().getPath();
    }

    void setPath(const char * path) {
        std::cout << "THE VALUE HAS : " << getParams().size() << " PARAMS " << std::endl;;
    }
};

}
