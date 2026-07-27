#pragma once

#include <functional>
#include <string>
#include <chrono>
#include <unordered_map>

namespace assist::core::helper {

class Scheduler {
public:

    typedef std::function<void()> SchedulingFunction;

    typedef struct SchedulingAsyncFunction_s {
        SchedulingAsyncFunction_s(SchedulingFunction f,SchedulingFunction c = NULL)
        : function(f)
        , callback(c) {}

        SchedulingFunction function;
        SchedulingFunction callback;
    } SchedulingAsyncFunction;

    typedef struct {
        std::string m_name;
        double m_ellapsed;
        double m_desiredEllapsedTime;
		std::chrono::high_resolution_clock::time_point m_update_timer;
        SchedulingFunction m_function;
        bool m_pause;
        unsigned m_nexec;
        unsigned m_fps;
    } SchedulingData;

    static bool isRunning();

    static void step();

    static void start();

    static void stop();

    static void cleanup();

    static const void * getCurrentProcess();

    static void pause();

    static void unpause(const void *);

    static Scheduler::SchedulingData & addScheduler(const void * key, const std::string & name, SchedulingFunction f, double ell = 0);

    static void removeScheduler(const void * key);

    static SchedulingData * getSchedulingData(const void * key);

    static bool hasSchedulingData(const void * key);

    static void addCleanup(void * key, std::function<void()> f);

    static void removeCleanup(void *key);

    static void executeLater(SchedulingFunction f,SchedulingFunction c=NULL);

    static unsigned getFPS();

    static const std::unordered_map<const void*,Scheduler::SchedulingData> & getData();

private:

    static void main_loop();

    static bool loop_unpause();
};

}
