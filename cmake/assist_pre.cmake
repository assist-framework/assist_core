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

macro(add_sofa)
endmacro()

macro(add_sofa_plugin)
endmacro()

macro(add_ros2_plugin)
endmacro()


macro(add_assist_plugin)
    message("[${ARGV0}]")

    _add_subdirectory(${ARGV1} ${CMAKE_BINARY_DIR}/build/${ARGV0})

    install(
        TARGETS ${ARGV0}
        EXPORT ${ARGV0}
    )

    export(
        EXPORT ${ARGV0}
        FILE "${CMAKE_BINARY_DIR}/cmake/${ARGV0}Targets.cmake"
    )
endmacro(add_assist_plugin)



