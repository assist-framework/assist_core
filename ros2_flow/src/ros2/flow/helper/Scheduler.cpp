#include <ros2/flow/helper/Scheduler.h>
#include <set>
#include <atomic>
#include <iostream>
#include <ros2/flow/helper/NameDecoder.h>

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
    g_update_mutex.unlock();
    s_lock = 0;
}

void Scheduler::addSchedulingObject(SchedulingObject * obj) {
    s_callbacks.insert(obj);
}

void Scheduler::removeSchedulingObject(SchedulingObject * obj) {
    s_callbacks.erase(obj);
}

void Scheduler::start() {
    g_running_mutex.lock();
    s_running = 1;
    s_lock = 0;

    for (auto it=s_callbacks.cbegin();it!=s_callbacks.cend();it++) {
        (*it)->m_update_timer = clock();
    }

    while (s_running) {
//        while (s_lock.load(std::memory_order_seq_cst)) continue;
//        std::cout << "LOCK:" << s_callbacks.size() << std::endl;

        if (s_lock == 1) continue;

        g_update_mutex.lock();
        for (auto it=s_callbacks.cbegin();it!=s_callbacks.cend();it++) {
            auto now = clock();
            auto diff = (now - (*it)->m_update_timer) / 1000.0;

            if (diff > (*it)->m_desiredEllapsedTime) {
                (*it)->update(diff);
                (*it)->m_update_timer = now;
            }
        }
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
