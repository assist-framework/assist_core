include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/exit.cmake")

set(ASSIST_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install)
set(ASSIST_INSTALL_LIBS ${CMAKE_BINARY_DIR}/install/lib)
set(ASSIST_INSTALL_BIN ${CMAKE_BINARY_DIR}/install/bin)
set(ASSIST_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/bin)

set(CMAKE_INSTALL_PREFIX ${ASSIST_INSTALL_PREFIX})
set(CMAKE_INSTALL_LIBS ${ASSIST_INSTALL_LIBS})
set(CMAKE_INSTALL_BIN ${ASSIST_INSTALL_BIN})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ASSIST_RUNTIME_OUTPUT_DIRECTORY})

list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/cmake")

set(Boost_FOUND TRUE)

macro(add_subdirectory)
endmacro()

macro(assist_create_plugin)
endmacro()

macro(sofa_create_package_with_targets)
endmacro()

macro(cmake_dependent_option)
endmacro()

macro(sofa_install_libraries)
endmacro()

macro(sofa_add_subdirectory)
endmacro()

macro(sofa_find_package)
endmacro()

macro(cuda_add_cublas_to_target)
endmacro()

macro(make_plugin_autoload)
endmacro()

macro(add_subdirectory_target)
endmacro()

macro(add_assist_plugin)
    message("[${ARGV0}]")

    _add_subdirectory(${ARGV1} ${CMAKE_BINARY_DIR}/build/${ARGV0})

    if (NOT TARGET ${ARGV0})
        message(WARNING "[add_assist_plugin] Target '${ARGV0}' not found after adding subdirectory '${ARGV1}'")
        return()
    endif()

    configure_file(${CMAKE_BINARY_DIR}/cmake/config/${ARGV0}.config.cmake.in
                   ${CMAKE_BINARY_DIR}/cmake/${ARGV0}Config.cmake @ONLY)

    install(
        TARGETS ${ARGV0}
        EXPORT ${ARGV0}
    )

    export(
        EXPORT ${ARGV0}
        FILE "${CMAKE_BINARY_DIR}/cmake/${ARGV0}Targets.cmake"
    )

    set_target_properties(${ARGV0} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN})
endmacro(add_assist_plugin)


# Set policy CMP0069 to NEW to avoid the error
if(POLICY CMP0069)
    cmake_policy(SET CMP0069 NEW)
endif()

macro(sofa_set_01)
endmacro()

macro(sofa_add_subdirectory_modules)
endmacro()

macro(sofa_add_targets_to_package)
endmacro()

macro(include)
    if(NOT "${ARGN}" MATCHES "SofaMacrosInstall|SofaMacrosConfigure")
        _include(${ARGN})
    endif()
endmacro()

macro(add_sofa)
    add_assist_plugin(${ARGN})
endmacro()

macro(add_sofa_plugin)
    add_assist_plugin(${ARGN})
endmacro()

macro(add_ros2_plugin)
endmacro()

macro(add_ros2_plugin_msgs)
endmacro()

macro(assist_create_autoload)
endmacro()

find_package(Threads REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(tinyxml2 REQUIRED)
find_package(ZLIB REQUIRED)
find_package(GTest REQUIRED)
find_package(Boost REQUIRED)
