#pragma once

#include <functional>
#include <mutex>
#include <iostream>

namespace ros2::flow::helper {

class Scheduler {
public:

    typedef std::function<void()> SchedulingFunction;

    typedef struct {
        double m_ellapsed;
        double m_desiredEllapsedTime;
        clock_t m_update_timer;
        SchedulingFunction m_function;
    } SchedulingData;

    static void start();

    static void stop();

    static void lock();

    static void unlock();

    static void addScheduler(void * key, SchedulingFunction f, double ell = 0);

    static void removeScheduler(void * key);

    static SchedulingData & getSchedulingData(void * key);

    static void addCleanup(void * key, std::function<void()> f);

    static void removeCleanup(void *key);

    static void executeAsync(SchedulingFunction f);
};

}
