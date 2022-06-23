#pragma once

#include <functional>
#include <mutex>
#include <iostream>

namespace ros2::flow::helper {

class Scheduler {
public:

//    class SchedulingObject {
//    public:
//        friend class Scheduler;

//        SchedulingObject() : m_desiredEllapsedTime(0.0) {
//            Scheduler::addSchedulingObject(this);

//        }

//        virtual ~SchedulingObject() {
//            helper::Scheduler::Scheduler::removeSchedulingObject(this);
//        }

//        virtual void update(double ell) = 0;

//        virtual void cleanup() {}

//        void setDesiredEllapsed(double e) {
//            m_update_timer = clock();
//            m_desiredEllapsedTime = e;
//        }

//    protected:
//        void endScheduler() {
//            removeSchedulingObject(this);
//            cleanup();
//        }


//    };

    typedef std::function<void(double)> SchedulingFunction;

    typedef struct {
        double m_desiredEllapsedTime;
        clock_t m_update_timer;
        SchedulingFunction m_function;
    } SchedulingData;

    static void start();

    static void stop();

    static void lock();

    static void unlock();

    static void addSchedulingFunction(void * key, SchedulingFunction f, double ell = 0);

    static void removeSchedulingFunction(void * key);

    static SchedulingData & getSchedulingData(void * key);

    static void addCleanup(void * key, std::function<void()> f);

    static void removeCleanup(void *key);
};

}
