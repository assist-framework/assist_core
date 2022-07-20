#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>
#include <ros2/flow/BaseObject.h>

namespace ros2::flow::helper {

class XmlLoader {
public:

    static bool loadXML(const std::string & fn,std::vector<flow::BaseObject::SPtr> & ctx);

    static bool saveXML(const std::string & fn,const std::vector<flow::BaseObject::SPtr> & ctx);

};

}
