#include <assist/core/helper/Scheduler.h>
#include <set>
#include <atomic>
#include <iostream>
#include <assist/core/helper/NameDecoder.h>
#include <thread>
#include <assist/core/helper/AdvancedTimer.h>

namespace assist::core::helper {

static std::unordered_map<const void*,Scheduler::SchedulingData> s_callbacks;
static std::unordered_map<const void*,std::function<void()> > s_cleanup;

static std::mutex g_update_mutex;
std::atomic<int> s_lock=0;
std::atomic<int> s_running;
std::thread::id s_maintThreadId;

static std::vector<Scheduler::SchedulingFunction> m_functions_async[2];
static unsigned m_functions_async_id;

void Scheduler::lock() {
    if (std::this_thread::get_id() == s_maintThreadId) return;

    s_lock.store(1,std::memory_order_release);
    g_update_mutex.try_lock();
}

void Scheduler::unlock() {
    if (std::this_thread::get_id() == s_maintThreadId) return;

    g_update_mutex.unlock();
    s_lock.store(0,std::memory_order_release);
}

Scheduler::SchedulingData & Scheduler::getSchedulingData(const void * key) {
    auto it = s_callbacks.find(key);
    if (it == s_callbacks.cend()) {
        std::cerr << "Cannot fund scheduling key" << std::endl;
        static SchedulingData d;
        return d;
    }

    return it->second;
}

Scheduler::SchedulingData & Scheduler::addScheduler(const void * key, const std::string & name, SchedulingFunction f, double ell) {
    lock();

    SchedulingData & d = s_callbacks[key];
    d.m_name = name;
    d.m_update_timer = std::chrono::high_resolution_clock::now();
    d.m_desiredEllapsedTime = ell;
    d.m_function = f;

    unlock();

    return d;
}

void Scheduler::removeScheduler(const void *key) {
    lock();

    s_callbacks.erase(key);

    unlock();
}

void Scheduler::start() {
    s_running = 1;
    s_lock = 0;
    s_maintThreadId = std::this_thread::get_id();

    for (auto it=s_callbacks.begin();it!=s_callbacks.end();it++) {
        it->second.m_update_timer = std::chrono::high_resolution_clock::now();
    }

    while (s_running) {
//        while (s_lock.load(std::memory_order_seq_cst)) continue;
//        std::cout << "LOCK:" << s_callbacks.size() << std::endl;

        if (s_lock.load(std::memory_order_acquire)) continue;
        g_update_mutex.lock();
//        lock();

        AdvancedTimer::updateStep();

        for (auto it=s_callbacks.begin(); it!=s_callbacks.end();++it ) {

            auto next_it = it; ++next_it;

            auto now = std::chrono::high_resolution_clock::now();
            auto diff = std::chrono::duration_cast<std::chrono::microseconds>(now - it->second.m_update_timer).count() / 1000.0;

            if (diff > it->second.m_desiredEllapsedTime) {
//                AdvancedTimer::stepBegin(it->second.m_name);

                it->second.m_ellapsed = diff;
                it->second.m_function();
                it->second.m_update_timer = now;

//                AdvancedTimer::stepEnd(it->second.m_name);
            }
            if(next_it == s_callbacks.end()) break;
        }

        if (m_functions_async[m_functions_async_id].size()) {
            unsigned old_id = m_functions_async_id;
            m_functions_async_id = (m_functions_async_id == 1) ? 0 : 1;

//            std::vector<Scheduler::SchedulingFunction> copy_function = m_functions_async;
            for (unsigned i=0;i<m_functions_async[old_id].size();i++)
                m_functions_async[old_id][i]();

            m_functions_async[old_id].clear();
        }

        g_update_mutex.unlock();
//        unlock();
    }

    for (auto it=s_cleanup.begin();it!=s_cleanup.end();it++)
        it->second();

    exit(0);
}

void Scheduler::executeAsync(SchedulingFunction f) {
    lock();
    m_functions_async[m_functions_async_id].push_back(f);
    unlock();
}

void Scheduler::stop() {
    s_running = false;
}


void Scheduler::addCleanup(void * key, std::function<void()> f) {
    lock();

    s_cleanup[key] = f;

    unlock();
}

void Scheduler::removeCleanup(void *key) {
    lock();

    s_cleanup.erase(key);

    unlock();
}

}
