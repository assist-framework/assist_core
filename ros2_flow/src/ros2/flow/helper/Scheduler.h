#pragma once

#include <functional>
#include <mutex>

namespace ros2::flow::helper {



class Scheduler {
public:

    class SchedulingObject {
    public:
        virtual void update() = 0;

        virtual void cleanup() {}

    protected:
        void endScheduler() {
            removeSchedulingObject(this);
            cleanup();
        }
    };

    static void start();

    static void stop();

    static void lock();

    static void unlock();

    static void addSchedulingObject(SchedulingObject *obj);

    static void removeSchedulingObject(SchedulingObject * obj);
};

}
