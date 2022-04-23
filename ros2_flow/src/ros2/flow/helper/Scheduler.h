#pragma once

#include <functional>
#include <mutex>

namespace ros2::flow::helper {

class Scheduler {
public:

    static long addCallback(const std::function<void()> & callback);

    static void removeCallback(long key);

    static long addCleanup(const std::function<void()> & callback);

    static void removeCleanup(long key);

    static void process_event();

    static void cleanup();

    static std::lock_guard<std::mutex> lock();

};

}
