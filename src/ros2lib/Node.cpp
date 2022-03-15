#include <ros2lib/Node.h>
#include <chrono>
#include <mutex>

namespace sofa::ros2lib {

//static std::mutex s_mutex;
static rclcpp::Node * s_node;

rclcpp::Node * getRos2Node() {
    return s_node;
}

void setMainNode(rclcpp::Node * main) {
    s_node = main;
}




}
