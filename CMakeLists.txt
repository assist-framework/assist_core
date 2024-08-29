cmake_minimum_required(VERSION 3.5)
project(assist_core)



set(CMAKE_CXX_STANDARD 20)
add_compile_options(-Wall -Wextra -Wpedantic)
#set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -Wall -O3 -fPIC" )
#set(CMAKE_C_FLAGS  "${CMAKE_C_FLAGS} -Wall -O3 -fPIC" )
#set(CMAKE_EXE_LINKER_FLAGS "-static")

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

add_subdirectory(tinyXML)

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME} PRIVATE tinyXML)

assist_create_autoload(${PROJECT_NAME} NO_AUTO_LOAD)


assist_create_autoload(${PROJECT_NAME} NO_AUTO_LOAD 
)
            