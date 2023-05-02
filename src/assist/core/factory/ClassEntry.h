#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <set>

namespace assist::core {

class BaseObjectDescription {
public:
     std::string className;
     std::string templateName;
     std::map<std::string, std::string> attributes;

     void setAttribute(const std::string name, const std::string val) {
        attributes[name] = val;
     }

     std::string getAttribute(const std::string name) const {
         std::map<std::string, std::string>::const_iterator it;
        if((it = attributes.find(name)) != attributes.cend())
            return it->second;
         else
            return std::string("");
     }

};

}
