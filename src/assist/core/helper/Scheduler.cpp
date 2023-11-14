#include <assist/core/helper/Scheduler.h>
#include <set>
#include <atomic>
#include <iostream>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/Context.h>

namespace assist::core::helper {

static bool s_running = false;
static std::map<const void*,Scheduler::SchedulingData> s_callbacks;
static std::map<const void*,std::function<void()> > s_cleanup;
static std::set<const void*> s_remove_callback;
static unsigned s_scheduler_fps = 0;
static unsigned s_scheduler_count = 0;
static AdvancedTimer::Time_t s_scheduler_timer;

static std::vector<Scheduler::SchedulingFunction> m_functions_async[2];
static unsigned m_functions_async_id;

bool Scheduler::hasSchedulingData(const void * key) {
    auto it = s_callbacks.find(key);
    return it != s_callbacks.cend();
}

Scheduler::SchedulingData * Scheduler::getSchedulingData(const void * key) {
    auto it = s_callbacks.find(key);
    if (it == s_callbacks.cend()) {
        std::cerr << "Cannot find scheduling key" << std::endl;
        return NULL;
    }

    return &it->second;
}

Scheduler::SchedulingData & Scheduler::addScheduler(const void * key, const std::string & name, SchedulingFunction f, double ell) {
    SchedulingData & d = s_callbacks[key];
    d.m_name = name;
    d.m_update_timer = std::chrono::high_resolution_clock::now();
    d.m_desiredEllapsedTime = ell;
    d.m_function = f;

    return d;
}

void Scheduler::removeScheduler(const void *key) {
    s_remove_callback.insert(key);
}

bool Scheduler::isRunning() {
    return s_running;
}

unsigned Scheduler::getFPS() {
    return s_scheduler_fps;
}

void Scheduler::start() {
    if (s_running) {
        std::cerr << "Error the sceduler is already running" << std::endl;
        return;
    }

    s_running = 1;

    for (auto it=s_callbacks.begin();it!=s_callbacks.end();it++) {
        it->second.m_update_timer = std::chrono::high_resolution_clock::now();
    }

    while (s_running) {
        s_scheduler_count++;

        AdvancedTimer::Time_t current = AdvancedTimer::getTime();
        if (std::chrono::duration_cast<std::chrono::microseconds>(current - s_scheduler_timer).count() > 1000000) {
            s_scheduler_timer = current;
            s_scheduler_fps = s_scheduler_count;
            s_scheduler_count = 0;
        }

//        AdvancedTimer::updateStep();

        for (auto it=s_callbacks.begin(); it!=s_callbacks.end();++it ) {
            if (it->second.m_desiredEllapsedTime <= 0) { //fast execution
//                helper::AdvancedTimer::stepBegin(it->second.m_name.c_str());
                it->second.m_function();
//                helper::AdvancedTimer::stepEnd(it->second.m_name.c_str());
            } else {
                auto now = std::chrono::high_resolution_clock::now();
                auto diff = std::chrono::duration_cast<std::chrono::microseconds>(now - it->second.m_update_timer).count() / 1000.0;

                if (diff > it->second.m_desiredEllapsedTime) {
                    it->second.m_ellapsed = diff;
                    helper::AdvancedTimer::stepBegin(it->second.m_name.c_str());
                    it->second.m_function();
                    helper::AdvancedTimer::stepEnd(it->second.m_name.c_str());
                    it->second.m_update_timer = now;
                }
            }            
        }

        if (m_functions_async[m_functions_async_id].size()) {
            unsigned old_id = m_functions_async_id;
            m_functions_async_id = (m_functions_async_id == 1) ? 0 : 1;

            for (unsigned i=0;i<m_functions_async[old_id].size();i++)
                m_functions_async[old_id][i]();

            m_functions_async[old_id].clear();
        }

        if (s_remove_callback.size()) {
            for (auto it=s_remove_callback.cbegin();it!=s_remove_callback.cend();it++) {
                s_callbacks.erase(*it);
            }
            s_remove_callback.clear();
        }
    }

    for (auto it=s_cleanup.begin();it!=s_cleanup.end();it++)
        it->second();

//    core::Context::getRootContext()->clear();

//    exit(0);
}

void Scheduler::executeLater(SchedulingFunction f) {
    m_functions_async[m_functions_async_id].push_back(f);
}

void Scheduler::stop() {
    s_running = false;
}


void Scheduler::addCleanup(void * key, std::function<void()> f) {
    s_cleanup[key] = f;
}

void Scheduler::removeCleanup(void *key) {
    s_cleanup.erase(key);
}

}
