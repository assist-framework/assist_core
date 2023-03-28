#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>

namespace ros2::flow::helper {

class BackTrace {
public:

    static void autodump();

    static void sig(int sig);

    static std::string SigDescription(int sig);

    static void dump();

};

}
