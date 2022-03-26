#pragma once

#include <ros2lib/Ros2Factory.h>
#include <sofa/type/Vec.h>
#include <sofa/type/vector.h>
#include <std_msgs/msg/int32.hpp>
#include <std_msgs/msg/u_int32.hpp>
#include <std_msgs/msg/float64.hpp>
#include <std_msgs/msg/float64_multi_array.hpp>
#include <std_msgs/msg/string.hpp>
#include <geometry_msgs/msg/point.hpp>
#include <geometry_msgs/msg/pose.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <geometry_msgs/msg/transform.hpp>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <geometry_msgs/msg/pose_array.hpp>
#include <geometry_msgs/msg/pose_stamped.hpp>
#include <geometry_msgs/msg/wrench_stamped.hpp>

namespace sofa::ros2 {

template<>
void toSofa(type::vector<type::Vec3d> & d,const geometry_msgs::msg::PoseArray & msg) {
    d.clear();
    for (unsigned i = 0; i < msg.poses.size(); i++) {
        d.push_back(type::Vec3d(msg.poses[i].position.x,
                                msg.poses[i].position.y,
                                msg.poses[i].position.z));
    }
}

template<>
void fromSofa(const type::vector<type::Vec3d> & d,geometry_msgs::msg::PoseArray & msg) {
    msg.poses.clear();
    for (unsigned i = 0; i < d.size(); i++) {
        geometry_msgs::msg::PoseArray::_poses_type::value_type P;
        P.position.set__x(d[i][0]).set__y(d[i][1]).set__z(d[i][2]);

        msg.poses.push_back(P);
    }
}


template<>
void toSofa(int & d,const std_msgs::msg::Int32 & msg) { d = msg.data; }

template<>
void fromSofa(const int & d,std_msgs::msg::Int32 & msg) { msg.data = d;}


template<>
void toSofa(unsigned int & d,const std_msgs::msg::UInt32 & msg) { d = msg.data; }

template<>
void fromSofa(const unsigned int & d,std_msgs::msg::UInt32 & msg) { msg.data = d;}



template<>
void toSofa(type::Vec3d & d,const geometry_msgs::msg::Point & msg) { d[0] = msg.x;d[1] = msg.y;d[2] = msg.z; }

template<>
void fromSofa(const type::Vec3d & d,geometry_msgs::msg::Point & msg) { msg.set__x(d[0]).set__y(d[1]).set__z(d[2]); }




template<>
void toSofa(std::string & d,const std_msgs::msg::String & msg) { d = msg.data; }

template<>
void fromSofa(const std::string & d,std_msgs::msg::String & msg) { msg.data = d; }





}
