#include <assist/core/helper/Scheduler.h>
#include <set>
#include <iostream>
#include <vector>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/model/Context.h>

namespace assist::core::helper {

static bool s_running = false;
static std::unordered_map<const void*,Scheduler::SchedulingData> s_callbacks;
static std::unordered_map<const void*,std::function<void()> > s_cleanup;
static std::set<const void*> s_remove_callback;
static unsigned s_scheduler_fps = 0;
static unsigned s_scheduler_count = 0;
static AdvancedTimer::Time_t s_scheduler_timer;
static const void* s_running_key = NULL;
static const void* s_unpause_key = NULL;
static std::vector<const void *> s_paused_keys;

static std::vector<Scheduler::SchedulingAsyncFunction> m_functions_async[2];
static unsigned m_functions_async_id;

const std::unordered_map<const void*,Scheduler::SchedulingData> & Scheduler::getData() {
    return s_callbacks;
}

bool Scheduler::hasSchedulingData(const void * key) {
    auto it = s_callbacks.find(key);
    return it != s_callbacks.cend();
}

Scheduler::SchedulingData * Scheduler::getSchedulingData(const void * key) {
    auto it = s_callbacks.find(key);
    if (it == s_callbacks.cend()) return NULL;
    return &it->second;
}

Scheduler::SchedulingData & Scheduler::addScheduler(const void * key, const std::string & name, SchedulingFunction f, double ell) {
    SchedulingData & d = s_callbacks[key];
    d.m_name = name;
    d.m_update_timer = std::chrono::high_resolution_clock::now();
    d.m_desiredEllapsedTime = ell;
    d.m_ellapsed = 0.0;
    d.m_function = f;
    d.m_pause = false;
    d.m_nexec = 0;
    d.m_fps = 0;

    return d;
}

void Scheduler::removeScheduler(const void *key) {
    s_remove_callback.insert(key);
}

const void * Scheduler::getCurrentProcess() {
    return s_running_key;
}

bool Scheduler::loop_unpause() {
    //return true means that the loop on the stack will return

    if (s_unpause_key != NULL) {
        if (s_paused_keys.empty()) {
            std::cerr << "[Scheduler] Cannot resume a process because no process is currently paused." << std::endl;
            s_unpause_key = NULL;
            return false;
        }

        const void * res = s_paused_keys.back();
        auto it = s_callbacks.find(res);
        if (it == s_callbacks.cend()) {
            std::cerr << "[Scheduler] Cannot resume the process because it is no longer registered." << std::endl;
            return true; // specific case where a paused process has been removed from scheduler.
        }

        //Test if this is the process we wan to unpause ... if yes, we don't need to pause anything
        if (s_unpause_key == res)  {
            s_running_key = s_unpause_key;
            s_unpause_key = NULL;
        }

        //remove last paused process
        s_paused_keys.resize(s_paused_keys.size()-1);

        it->second.m_pause = false;

        return true;
    }

    return false;
}

void Scheduler::main_loop() {
    while (s_running) {
        step();
        if (loop_unpause()) return;
    }
}

void Scheduler::pause() {
    if (s_running_key == NULL) {
        std::cerr << "[Scheduler] Cannot pause because no scheduled process is currently running." << std::endl;
        return;
    }

    auto it = s_callbacks.find(s_running_key);
    if (it == s_callbacks.cend()) {
        std::cerr << "[Scheduler] Cannot pause because the current process is no longer registered." << std::endl;
        return;
    }

    if (it->second.m_pause) {
        std::cerr << "[Scheduler] Process '" << it->second.m_name << "' is already paused." << std::endl;
        return;
    }

    //call a new loop pausing the process
    s_paused_keys.push_back(s_running_key);
    s_running_key = NULL;
    it->second.m_pause = true;
    main_loop();
}

void Scheduler::unpause(const void * process) {
    s_unpause_key = process;
}


bool Scheduler::isRunning() {
    return s_running;
}

unsigned Scheduler::getFPS() {
    return s_scheduler_fps;
}

void Scheduler::step() {
    s_scheduler_count++;

    AdvancedTimer::Time_t current = AdvancedTimer::getTime();
    if (std::chrono::duration_cast<std::chrono::microseconds>(current - s_scheduler_timer).count() > 1000000) {
        s_scheduler_timer = current;
        s_scheduler_fps = s_scheduler_count;
        s_scheduler_count = 0;

        for (auto it=s_callbacks.begin(); it!=s_callbacks.end();++it ) {
            it->second.m_fps = it->second.m_nexec;
            it->second.m_nexec = 0;
        }
    }

//        AdvancedTimer::updateStep();

    std::vector<const void*> scheduled;
    scheduled.reserve(s_callbacks.size());
    for (const auto& [key, data] : s_callbacks) scheduled.push_back(key);

    for (const void* key : scheduled) {
        auto it = s_callbacks.find(key);
        if (it == s_callbacks.end()) continue;
        s_running_key = key;
        if (it->second.m_pause) {
            s_running_key = NULL;
            continue;
        }

        auto now = std::chrono::high_resolution_clock::now();
        auto diff = std::chrono::duration_cast<std::chrono::microseconds>(now - it->second.m_update_timer).count() / 1000.0;
        it->second.m_ellapsed = diff;

        const bool fast = it->second.m_desiredEllapsedTime <= 0;
        if (fast || diff > it->second.m_desiredEllapsedTime) {
            auto function = it->second.m_function;
            auto timer = fast ? AdvancedTimer::RecordRef{} : helper::AdvancedTimer::stepBegin(it->second.m_name.c_str());
            // Publish this frame's origin before the callback so a viewer
            // running inside it can read elapsed time without profiling.
            it->second.m_update_timer = now;
            function();
            if (auto updated = s_callbacks.find(key); updated != s_callbacks.end())
                updated->second.m_nexec++;
            if (!fast) helper::AdvancedTimer::stepEnd(timer);
        }

        s_running_key = NULL;
    }

    if (m_functions_async[m_functions_async_id].size()) {
        unsigned old_id = m_functions_async_id;
        m_functions_async_id = (m_functions_async_id == 1) ? 0 : 1;

        for (unsigned i=0;i<m_functions_async[old_id].size();i++) {
            const SchedulingAsyncFunction & fct = m_functions_async[old_id][i];
            fct.function();
            if (fct.callback) fct.callback();
        }

        m_functions_async[old_id].clear();
    }

    if (s_remove_callback.size()) {
        for (auto it=s_remove_callback.cbegin();it!=s_remove_callback.cend();it++) {
            s_callbacks.erase(*it);
        }
        s_remove_callback.clear();
    }
}

void Scheduler::start() {
    if (s_running) return;

    s_running = 1;

    main_loop();

    cleanup();
}

void Scheduler::cleanup() {
    for (auto it=s_cleanup.begin();it!=s_cleanup.end();it++)
        it->second();
}

void Scheduler::executeLater(SchedulingFunction f,SchedulingFunction c) {
    m_functions_async[m_functions_async_id].push_back(SchedulingAsyncFunction(f,c));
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
