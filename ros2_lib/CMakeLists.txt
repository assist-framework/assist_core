cmake_minimum_required(VERSION 3.5)
project(ros2_lib)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

# find dependencies
#find_package(ament_cmake REQUIRED)
#find_package(ament_cmake_auto REQUIRED)

include_directories(src/)

#set(required_dependencies
#        "rclcpp"
#        "std_msgs"
#        "geometry_msgs"
#)
#ament_auto_find_build_dependencies(REQUIRED ${required_dependencies})

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} )
