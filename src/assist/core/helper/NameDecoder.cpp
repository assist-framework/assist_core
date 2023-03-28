#include <iostream>
#include <assist/core/helper/NameDecoder.h>

#ifdef __GNUC__
#include <cxxabi.h>
#endif

namespace assist::core::helper {

/// Helper method to BaseClass::decode the type name
std::string NameDecoder::decodeFullName(const std::type_info& t) {
    std::string name;
#ifdef __GNUC__
    int status;
//    /* size_t length; */ // although it should, length would not be filled in by the following call
    char* allocname = abi::__cxa_demangle(t.name(), 0, /*&length*/0, &status);
    if(allocname == 0)
    {
        std::cerr << "BaseClass" << "decodeFullName: Unable to demangle symbol: " << t.name();
    }
    else
    {
        int length = 0;
        while(allocname[length] != '\0')
        {
            length++;
        }
        name.resize(length);
        for(int i=0; i<(int)length; i++)
            name[i] = allocname[i];
        free(allocname);
    }
#else
    name = t.name();
#endif
    return name;
}

/// Extract the class name (removing namespaces and templates)
std::string NameDecoder::decodeClassName(const std::type_info& t) {
    std::string realname = decodeFullName(t);

    size_t ntemplate = realname.find_first_of('<');
    if (ntemplate!=std::string::npos) {
        realname = realname.substr(0,ntemplate);
    }

    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return realname;
    else return realname.substr(npos+1,realname.size());
}

/// Extract the namespace (removing class name and templates)
std::string NameDecoder::decodeNamespaceName(const std::type_info& t) {
    std::string realname = decodeFullName(t);

    size_t ntemplate = realname.find_first_of('<');
    if (ntemplate!=std::string::npos) {
        realname = realname.substr(0,ntemplate+1);
    }

    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return realname;
    else return realname.substr(0,npos-1);
}

/// Decode the template name (removing namespaces and class name)
std::string NameDecoder::decodeTemplateName(const std::type_info& t) {
    std::string realname = decodeFullName(t);

    size_t npos_begin = realname.find_first_of('<');
    size_t npos_end = realname.find_last_of('>');

    if (npos_begin==std::string::npos) return "";
    if (npos_end==std::string::npos) return "";

    return realname.substr(npos_begin+1,npos_end-npos_begin-1);
}

}
