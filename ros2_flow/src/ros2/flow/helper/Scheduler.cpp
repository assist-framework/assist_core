#include <ros2/flow/helper/Scheduler.h>
#include <set>
#include <atomic>

namespace ros2::flow::helper {

static std::set<Scheduler::SchedulingObject*> s_callbacks;
static std::mutex g_update_mutex;
static std::mutex g_running_mutex;
std::atomic<int> s_lock;
std::atomic<int> s_running;

void Scheduler::lock() {
    s_lock = 1;
    g_update_mutex.lock();
}

void Scheduler::unlock() {
    s_lock = 0;
    g_update_mutex.unlock();
}

void Scheduler::addSchedulingObject(SchedulingObject * obj) {
    g_update_mutex.lock();
    s_callbacks.insert(obj);
    g_update_mutex.unlock();
}

void Scheduler::removeSchedulingObject(SchedulingObject * obj) {
    g_update_mutex.lock();
    s_callbacks.erase(obj);
    g_update_mutex.unlock();
}

void Scheduler::start() {
    g_running_mutex.lock();
    s_running = 1;
    while (s_running) {
        if (s_lock) continue;

        g_update_mutex.lock();
        for (auto it=s_callbacks.cbegin();it!=s_callbacks.cend();it++)
            (*it)->update();
        g_update_mutex.unlock();
    }
    g_running_mutex.unlock();
}

void Scheduler::stop() {
    s_running = false;
    g_running_mutex.lock();
    g_running_mutex.unlock();

    for (auto it=s_callbacks.cbegin();it!=s_callbacks.cend();it++)
        (*it)->cleanup();
}

}
