#pragma once

#include <iostream>

namespace ros2::flow::helper {

class Messaging {
public:

    static void redirectLogging(bool b);

    static bool loggingRedirected();

};

}
