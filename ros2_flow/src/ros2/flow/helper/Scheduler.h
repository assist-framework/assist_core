#pragma once

#include <functional>
#include <mutex>
#include <iostream>

namespace ros2::flow::helper {

class Scheduler {
public:

    class SchedulingObject {
    public:
        friend class Scheduler;

        SchedulingObject() : m_desiredEllapsedTime(0.0) {
            Scheduler::addSchedulingObject(this);
            m_update_timer = clock();
            m_desiredEllapsedTime = 0;
        }

        virtual ~SchedulingObject() {
            helper::Scheduler::Scheduler::removeSchedulingObject(this);
        }

        virtual void update(double ell) = 0;

        virtual void cleanup() {}

        void setDesiredEllapsed(double e) {
            m_update_timer = clock();
            m_desiredEllapsedTime = e;
        }

    protected:
        void endScheduler() {
            removeSchedulingObject(this);
            cleanup();
        }

        double m_desiredEllapsedTime;
        clock_t m_update_timer;
    };

    static void start();

    static void stop();

    static void lock();

    static void unlock();

    static void addSchedulingObject(SchedulingObject *obj);

    static void removeSchedulingObject(SchedulingObject * obj);
};

}
