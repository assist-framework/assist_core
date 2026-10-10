cmake_minimum_required(VERSION 3.10)
project(assist_core)

set(CMAKE_CXX_STANDARD 20)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
)

# Keep platform-specific code behind the unchanged public Assist APIs.
set(_assist_helper_dir "${CMAKE_CURRENT_SOURCE_DIR}/src/assist/core/helper")
if(WIN32)
    list(REMOVE_ITEM SOURCE_FILES
        "${_assist_helper_dir}/BackTrace.cpp"
        "${_assist_helper_dir}/PluginRepository.cpp"
        "${_assist_helper_dir}/Cast.cpp"
    )
else()
    list(REMOVE_ITEM SOURCE_FILES
        "${_assist_helper_dir}/BackTraceWindows.cpp"
        "${_assist_helper_dir}/PluginRepositoryWindows.cpp"
        "${_assist_helper_dir}/CastWindows.cpp"
    )
endif()

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})

if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    target_compile_definitions(${PROJECT_NAME} PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    target_link_libraries(${PROJECT_NAME} PRIVATE dbghelp psapi)
endif()
