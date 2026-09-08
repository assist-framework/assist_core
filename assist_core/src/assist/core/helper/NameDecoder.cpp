#include <iostream>
#include <assist/core/helper/NameDecoder.h>

#ifdef __GNUC__
#include <cxxabi.h>
#endif

namespace assist::core::helper {

static inline std::string _decodeFullName(const char * classname) {
#ifdef __GNUC__
    std::string result;

    int status;
    char * allocname = abi::__cxa_demangle(classname, 0, /*&length*/0, &status);
    if(allocname == 0) {
<<<<<<< HEAD
        std::cerr << "BaseClass" << "decodeFullName: Unable to demangle symbol: " << classname;
=======
        std::cerr << "[TypeName] Unable to decode C++ type symbol: " << classname << std::endl;
>>>>>>> decorator
        result = classname;
    } else {
        int length = 0;
        while(allocname[length] != '\0')
        {
            length++;
        }
        result.resize(length);
        for(int i=0; i<(int)length; i++)
            result[i] = allocname[i];
        free(allocname);
    }

    // remove spaces
    size_t offset = 0;
    for(size_t i = 0; i < result.size(); ++i) {
        if(result[i] == ' ') continue;
        if(offset > 0)
            result[offset] = result[i];
        ++offset;
    }
    result.resize(offset);
    return result;
#else
    return classname;
#endif
}

static inline std::string _decodeClassName(std::string realname) {
    size_t ntemplate = realname.find_first_of('<');
    if (ntemplate!=std::string::npos) {
        realname = realname.substr(0,ntemplate);
    }

    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return realname;
    else return realname.substr(npos+1,realname.size());
}

static inline std::string _decodeNamespaceName(std::string realname) {
    size_t ntemplate = realname.find_first_of('<');
    if (ntemplate!=std::string::npos) {
        realname = realname.substr(0,ntemplate+1);
    }

    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return "";
    else return realname.substr(0,npos-1);
}

static inline std::string _decodeTemplateName(std::string realname) {
    size_t npos_begin = realname.find_first_of('<');
    size_t npos_end = realname.find_last_of('>');

    if (npos_begin==std::string::npos) return "";
    if (npos_end==std::string::npos) return "";

    return realname.substr(npos_begin+1,npos_end-npos_begin-1);
}

static inline std::string _decodeFullClassName(std::string realname) {
    std::string class_name = realname;
    std::string template_name = "";

    size_t ntemplate = class_name.find_first_of('<');
    if (ntemplate!=std::string::npos) {
        template_name = class_name.substr(ntemplate,class_name.size()-1);
        size_t npos = template_name.find_last_of(':');
        if (npos!=std::string::npos) {
            template_name = template_name.substr(npos+1,template_name.size());
        }

        class_name = class_name.substr(0,ntemplate);
    }

    size_t npos = class_name.find_last_of(':');
    if (npos!=std::string::npos) {
        class_name = class_name.substr(npos+1,realname.size());
    }

    if (template_name.empty()) {
        return class_name;
    } else {
        return class_name + "<" + template_name + ">";
    }
}

std::string NameDecoder::decodeFullName(const std::type_info& t) { return _decodeFullName(t.name()); }

std::string NameDecoder::decodeFullName(const std::type_index & t) { return _decodeFullName(t.name()); }

std::string NameDecoder::decodeClassName(const std::type_info& t) { return _decodeClassName(decodeFullName(t)); }

std::string NameDecoder::decodeNamespaceName(const std::type_info& t) { return _decodeNamespaceName(decodeFullName(t)); }

std::string NameDecoder::decodeTemplateName(const std::type_info& t) { return _decodeTemplateName(decodeFullName(t));  }

std::string NameDecoder::decodeFullClassName(const std::type_info& t) { return _decodeFullClassName(decodeFullName(t)); }

std::string NameDecoder::decodeClassName(const std::type_index& t) { return _decodeClassName(decodeFullName(t)); }

std::string NameDecoder::decodeNamespaceName(const std::type_index& t) { return _decodeNamespaceName(decodeFullName(t)); }

std::string NameDecoder::decodeTemplateName(const std::type_index& t) { return _decodeTemplateName(decodeFullName(t)); }

std::string NameDecoder::decodeFullClassName(const std::type_index& t) { return _decodeFullClassName(decodeFullName(t)); }

}
