cmake_minimum_required(VERSION 3.5)
project(tinyXML)

set(CMAKE_CXX_STANDARD 11)
add_compile_options(-Wall -Wextra -Wpedantic)
add_definitions(-w)
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -Wall -O3 -fPIC" )
set(CMAKE_C_FLAGS  "${CMAKE_C_FLAGS} -Wall -O3 -fPIC" )
#set(CMAKE_EXE_LINKER_FLAGS "-static")

include_directories(src/tinyxml)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)


file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

add_library(${PROJECT_NAME} STATIC ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} )


assist_create_plugin(${PROJECT_NAME})
            
