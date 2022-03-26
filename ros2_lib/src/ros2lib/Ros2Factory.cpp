#include <ros2lib/Ros2Factory.inl>
#include <sofa/core/objectmodel/DataFileName.h>

namespace sofa::ros2 {

static FactoryRos2 * s_factory = NULL;

FactoryRos2 * FactoryRos2::getFactory() {
    if (s_factory == NULL) s_factory = new FactoryRos2();
    return s_factory;
}

int regClassRos2 = FactoryRos2::RegisterClass()
.add<int,std_msgs::msg::Int32>()
.add<unsigned,std_msgs::msg::UInt32>()
.add<double,std_msgs::msg::Float64>()
.add<std::string, std_msgs::msg::String >()
.add<type::Vec3d, geometry_msgs::msg::Point>()
.add<type::vector<type::Vec3d>, geometry_msgs::msg::PoseArray>()
;

}
