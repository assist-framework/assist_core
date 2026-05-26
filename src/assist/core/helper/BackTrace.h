#pragma once

#include <string>
#include <vector>
#include <limits>

namespace assist::core::helper {

class BackTrace {
public:

    static void autodump();

    static void sig(int sig);

    static std::string SigDescription(int sig);

    static void dump(size_t maxEntries=std::numeric_limits<unsigned int>::max());

    static std::vector<std::string> getTrace(size_t maxEntries);
};

}
