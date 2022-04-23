#include <ros2/flow/helper/Scheduler.h>
#include <map>


namespace ros2::flow::helper {

static std::map<long, std::function<void()>> s_callbacks;
static std::map<long, std::function<void()>> s_cleanup;
static std::mutex g_pages_mutex;

std::lock_guard<std::mutex> Scheduler::lock() {
    return std::lock_guard<std::mutex>(g_pages_mutex);
}

long Scheduler::addCallback(const std::function<void()> & c) {
    std::lock_guard<std::mutex> guard(g_pages_mutex);
    long addr = reinterpret_cast<long>(&c);
    s_callbacks[addr] = c;
    return addr;
}

void Scheduler::removeCallback(long key) {
    std::lock_guard<std::mutex> guard(g_pages_mutex);
    s_callbacks.erase(key);
}

void Scheduler::process_event() {
    std::lock_guard<std::mutex> guard(g_pages_mutex);
    for (auto it=s_callbacks.cbegin();it!=s_callbacks.cend();it++) it->second();
}

void Scheduler::cleanup() {
    std::lock_guard<std::mutex> guard(g_pages_mutex);
    for (auto it=s_cleanup.cbegin();it!=s_cleanup.cend();it++) it->second();
}


long Scheduler::addCleanup(const std::function<void()> & c) {
    std::lock_guard<std::mutex> guard(g_pages_mutex);
    long addr = reinterpret_cast<long>(&c);
    s_cleanup[addr] = c;
    return addr;
}

void Scheduler::removeCleanup(long key) {
    std::lock_guard<std::mutex> guard(g_pages_mutex);
    s_cleanup.erase(key);
}


}
