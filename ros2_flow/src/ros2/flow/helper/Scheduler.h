#pragma once

#include <functional>

namespace ros2::flow::helper {

class Scheduler {
public:

    static void addCallback(std::function<void()> callback);

    static void addCleanup(std::function<void()> callback);

    static void process_event();

    static void cleanup();

    static int & argc();

    static const char ** argv();

};

}
