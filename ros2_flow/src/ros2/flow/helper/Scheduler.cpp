#include <ros2/flow/helper/Scheduler.h>
#include <map>
#include <atomic>

namespace ros2::flow::helper {

static std::map<long, std::function<void()>> s_callbacks;
static std::map<long, std::function<void()>> s_cleanup;
static std::mutex g_pages_mutex;
std::atomic<int> s_lock;

void Scheduler::lock() {
    s_lock = 1;
    g_pages_mutex.lock();
}

void Scheduler::unlock() {
    s_lock = 0;
    g_pages_mutex.unlock();
}

long Scheduler::addCallback(const std::function<void()> & c) {
    g_pages_mutex.lock();
    long addr = reinterpret_cast<long>(&c);
    s_callbacks[addr] = c;
    g_pages_mutex.unlock();
    return addr;
}

void Scheduler::removeCallback(long key) {
    g_pages_mutex.lock();
    s_callbacks.erase(key);
    g_pages_mutex.unlock();
}

void Scheduler::process_event() {
    if (s_lock) return;
    g_pages_mutex.lock();
    for (auto it=s_callbacks.cbegin();it!=s_callbacks.cend();it++) it->second();
    g_pages_mutex.unlock();
}

void Scheduler::cleanup() {
    if (s_lock) return;
    g_pages_mutex.lock();
    for (auto it=s_cleanup.cbegin();it!=s_cleanup.cend();it++) it->second();
    g_pages_mutex.unlock();
}


long Scheduler::addCleanup(const std::function<void()> & c) {
    g_pages_mutex.lock();
    long addr = reinterpret_cast<long>(&c);
    s_cleanup[addr] = c;
    g_pages_mutex.unlock();
    return addr;
}

void Scheduler::removeCleanup(long key) {
    g_pages_mutex.lock();
    s_cleanup.erase(key);
    g_pages_mutex.unlock();
}


}
