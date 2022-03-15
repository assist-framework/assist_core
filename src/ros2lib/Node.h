#pragma once

#include <rclcpp/rclcpp.hpp>

namespace sofa::ros2lib {

extern void setMainNode(rclcpp::Node * main);

extern rclcpp::Node * getRos2Node();


}
