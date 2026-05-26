#pragma once

#include <iostream>
#include <sstream>
#include <set>
#include <memory>
#include <map>
#include <typeindex>

namespace assist::core::helper {

class NameDecoder {
public:

    /// Helper method to BaseClass::decode the type name
    static std::string decodeFullName(const std::type_info& t);

    /// Extract the class name (removing namespaces and templates)
    static std::string decodeClassName(const std::type_info& t);

    /// Extract the namespace (removing class name and templates)
    static std::string decodeNamespaceName(const std::type_info& t);

    /// Decode the template name (removing namespaces and class name)
    static std::string decodeTemplateName(const std::type_info& t);

    /// Extract the class name  and template (removing namespaces)
    static std::string decodeFullClassName(const std::type_info& t);


    /// Helper method to BaseClass::decode the type name
    static std::string decodeFullName(const std::type_index & t);

    /// Extract the class name (removing namespaces and templates)
    static std::string decodeClassName(const std::type_index & t);

    /// Extract the namespace (removing class name and templates)
    static std::string decodeNamespaceName(const std::type_index & t);

    /// Decode the template name (removing namespaces and class name)
    static std::string decodeTemplateName(const std::type_index & t);

    /// Extract the class name  and template (removing namespaces)
    static std::string decodeFullClassName(const std::type_index & t);
};

}

namespace std {

inline std::ostream& operator<<(std::ostream& os, const std::type_info& t) {
    return os << assist::core::helper::NameDecoder::decodeFullName(t);
}

inline std::ostream& operator<<(std::ostream& os, const std::type_info* t) {
    if (t) return os << *t;
    return os << "nullptr";
}

}

