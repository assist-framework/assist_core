cmake_minimum_required(VERSION 3.5)
project(ros2_lib_qt)

set(CMAKE_CXX_STANDARD 17)
add_compile_options(-Wall -Wextra -Wpedantic)

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(ament_cmake_auto REQUIRED)

include_directories(src/)

set(required_dependencies
        "rclcpp"
        "ros2_lib"
)
ament_auto_find_build_dependencies(REQUIRED ${required_dependencies})

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

set(CMAKE_AUTOMOC ON)
find_package(Qt5 COMPONENTS Core Widgets Gui OpenGL REQUIRED)

find_package(ros2_lib REQUIRED )

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} Qt5::Core Qt5::Widgets Qt5::Gui Qt5::OpenGL)

target_include_directories(${PROJECT_NAME} PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>"
    "$<INSTALL_INTERFACE:src>"
)

ament_target_dependencies(${PROJECT_NAME} ${required_dependencies})
ament_export_targets(${PROJECT_NAME}Targets HAS_LIBRARY_TARGET)
ament_export_dependencies(${required_dependencies})

install(
  DIRECTORY src/
  DESTINATION src
)

install(
  TARGETS ${PROJECT_NAME}
  EXPORT ${PROJECT_NAME}Targets
  LIBRARY DESTINATION ${ros2_lib_DIR}/../../../lib
  ARCHIVE DESTINATION ${ros2_lib_DIR}/../../../lib
  RUNTIME DESTINATION ${ros2_lib_DIR}/../../../bin
  INCLUDES DESTINATION src
)

ament_auto_package()
