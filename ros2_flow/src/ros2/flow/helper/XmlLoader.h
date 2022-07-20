#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>
#include <ros2/flow/Context.h>

namespace ros2::flow::helper {

class XmlLoader {
public:

    static bool loadXML(const std::string & fn,Context::SPtr & ctx);

    static bool saveXML(const std::string & fn,const Context::SPtr & ctx);

};

}
