#pragma once

#include <string>
#include <functional>

namespace ros2::flow::qt {

class QtScheduler {
public:

    static void qt_execute_async(std::function<void()> );

    static void qt_start(int &argc, char **&argv);

    static void qt_stop();

    static void synchronize();

};

}
