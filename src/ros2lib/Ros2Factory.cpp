#include <ros2lib/Ros2Factory.inl>
#include <sofa/core/objectmodel/DataFileName.h>

namespace sofa::ros2 {

int regClassRos2 = FactoryRos2::RegisterClass()
.add<int,std_msgs::msg::Int32>()
.add<double,std_msgs::msg::Float64>()
.add<std::string, std_msgs::msg::String >()
.add<type::Vec3d, geometry_msgs::msg::Point>()
.add<core::objectmodel::DataFileName, std_msgs::msg::String >()

//.add<type::vector<type::Vec3d>, geometry_msgs::msg::PoseArray>()
;

}
