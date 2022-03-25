#include <iostream>
#include <sofa/core/objectmodel/Base.h>
#include <sofa/core/objectmodel/BaseObject.h>

#ifdef __GNUC__
#include <cxxabi.h>
#endif

static bool s_redirectLogging = true;

namespace sofa {

namespace core {

namespace objectmodel {

void Base::redirectLogging(bool b) {
    s_redirectLogging = b;
}

bool Base::loggingRedirected() {
    return s_redirectLogging;
}

/// Helper method to BaseClass::decode the type name
std::string Base::decodeFullName(const std::type_info& t) {
    std::string name;
#ifdef __GNUC__
    int status;
    /* size_t length; */ // although it should, length would not be filled in by the following call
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
std::string Base::decodeClassName(const std::type_info& t) {
    std::string realname = decodeFullName(t);
    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return realname;

    realname = realname.substr(npos+1);
    npos = realname.find_first_of('<');

    if (npos==std::string::npos) return realname;
    return realname.substr(0,npos);
}

/// Extract the namespace (removing class name and templates)
std::string Base::decodeNamespaceName(const std::type_info& t) {
    std::string realname = decodeFullName(t);
    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return realname;
    else return realname.substr(0,npos-1);
}

/// Decode the template name (removing namespaces and class name)
std::string Base::decodeTemplateName(const std::type_info& t) {
    std::string realname = decodeFullName(t);

    size_t npos_begin = realname.find_last_of('<');
    size_t npos_end = realname.find_last_of('>');

    if (npos_begin==std::string::npos) return "";
    if (npos_end==std::string::npos) return "";

    return realname.substr(npos_begin+1,npos_end-npos_begin-1);
}

}

}

}
