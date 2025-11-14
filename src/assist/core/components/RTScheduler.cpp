#include <assist/core/components/RTScheduler.h>
#include <assist/core/ObjectFactory.h>
#include <iostream>

namespace assist::core {

int RTSchedulerClass = RegisterObject()
.add_task<RTScheduler>(R"(**RTScheduler** is a real-time scheduler component for managing and executing periodic tasks.

        It ensures tasks are executed within specified time constraints, monitors performance, and emits events to notify connected components of scheduling updates.
        This makes it ideal for **time-critical applications** in areas like robotics and simulation.

        \image html rt.png "RTScheduler" width=20%)");

}
