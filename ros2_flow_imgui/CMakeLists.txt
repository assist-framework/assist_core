cmake_minimum_required(VERSION 3.5)
project(ros2_flow_imgui)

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

find_package(glfw3 3.3 REQUIRED)
include_directories(/usr/include/imgui/)

#find_package(glad REQUIRED)
#find_package(imgui REQUIRED)
#find_package(ImGui REQUIRED)
#find_package(Vulkan REQUIRED)

find_package(GLEW REQUIRED)
include_directories(${GLEW_INCLUDE_DIRS})

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} 
                      ros2_flow 
                      ros2_flow_gui
                      glfw
                      imgui
                      stb
                      freetype
#                      glad
#                      glm
                      GL GLU GLEW GLEW)

create_package()
