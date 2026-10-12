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
        "${_assist_helper_dir}/BackTraceMac.cpp"
        "${_assist_helper_dir}/PluginRepositoryMac.cpp"
        "${_assist_helper_dir}/CastMac.cpp"
    )
elseif(APPLE)
    list(REMOVE_ITEM SOURCE_FILES
        "${_assist_helper_dir}/BackTrace.cpp"
        "${_assist_helper_dir}/PluginRepository.cpp"
        "${_assist_helper_dir}/Cast.cpp"
        "${_assist_helper_dir}/BackTraceWindows.cpp"
        "${_assist_helper_dir}/PluginRepositoryWindows.cpp"
        "${_assist_helper_dir}/CastWindows.cpp"
    )
else()
    list(REMOVE_ITEM SOURCE_FILES
        "${_assist_helper_dir}/BackTraceWindows.cpp"
        "${_assist_helper_dir}/PluginRepositoryWindows.cpp"
        "${_assist_helper_dir}/CastWindows.cpp"
        "${_assist_helper_dir}/BackTraceMac.cpp"
        "${_assist_helper_dir}/PluginRepositoryMac.cpp"
        "${_assist_helper_dir}/CastMac.cpp"
    )
endif()

add_library(${PROJECT_NAME} SHARED ${SOURCE_FILES} ${HEADER_FILES})

if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
    # The normal primary project receives MSVC and Windows options from
    # assist.cmake. Preserve the standalone-core CI which does not include it.
    if(NOT COMMAND assist_apply_compile_options)
        target_compile_definitions(${PROJECT_NAME} PRIVATE
            NOMINMAX WIN32_LEAN_AND_MEAN)
        if(MSVC)
            target_compile_options(${PROJECT_NAME} PRIVATE /bigobj)
        endif()
    endif()
    # WinSDK .lib names are system dependencies but CMake find_library() may
    # not discover them on Visual Studio runners. Assist's dependency graph
    # otherwise labels dbghelp/psapi as missing *internal* targets and disables
    # assist_core plus every dependent GUI module. Imported interface targets
    # preserve the real SDK linkage and allow honest target activation.
    if(NOT TARGET AssistWindows::DbgHelp)
        add_library(AssistWindows::DbgHelp INTERFACE IMPORTED)
        set_property(TARGET AssistWindows::DbgHelp
                     PROPERTY INTERFACE_LINK_LIBRARIES dbghelp)
    endif()
    if(NOT TARGET AssistWindows::Psapi)
        add_library(AssistWindows::Psapi INTERFACE IMPORTED)
        set_property(TARGET AssistWindows::Psapi
                     PROPERTY INTERFACE_LINK_LIBRARIES psapi)
    endif()
    target_link_libraries(${PROJECT_NAME} PRIVATE
        AssistWindows::DbgHelp AssistWindows::Psapi)
endif()
