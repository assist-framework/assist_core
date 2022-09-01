cmake_minimum_required(VERSION 3.5)
project(ros2_flow_qt)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

find_package(ros2_flow REQUIRED)
find_package(ros2_flow_gui REQUIRED)

set(CMAKE_AUTOMOC ON)
find_package(Qt5 COMPONENTS Core Widgets Gui OpenGL REQUIRED)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
                      ros2_flow
                      ros2_flow_gui
                      Qt5::Core Qt5::Widgets Qt5::Gui Qt5::OpenGL
                      )

create_package()
