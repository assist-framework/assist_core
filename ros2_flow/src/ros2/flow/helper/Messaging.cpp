#include <ros2/flow/helper/Messaging.h>

namespace ros2::flow::helper {

static bool s_redirectLogging = true;

void Messaging::redirectLogging(bool b) {
    s_redirectLogging = b;
}

bool Messaging::loggingRedirected() {
    return s_redirectLogging;
}


}
