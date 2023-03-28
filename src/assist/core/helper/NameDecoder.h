#pragma once

#include <iostream>
#include <sstream>
#include <set>
#include <memory>
#include <map>

namespace assist::core::helper {

class NameDecoder {
public:

    static std::string decodeFullName(const std::type_info& t);

    static std::string decodeClassName(const std::type_info& t);

    static std::string decodeNamespaceName(const std::type_info& t);

    static std::string decodeTemplateName(const std::type_info& t);

};

}

