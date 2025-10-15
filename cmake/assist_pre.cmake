include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/exit.cmake")

set(ASSIST_BINARY_DIR "${CMAKE_BINARY_DIR}/assist")

set(ASSIST_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install)
set(ASSIST_INSTALL_LIBS ${CMAKE_BINARY_DIR}/install/lib)
set(ASSIST_INSTALL_BIN ${CMAKE_BINARY_DIR}/install/bin)
set(ASSIST_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/bin)


set(CMAKE_INSTALL_PREFIX ${ASSIST_INSTALL_PREFIX})
set(CMAKE_INSTALL_LIBS ${ASSIST_INSTALL_LIBS})
set(CMAKE_INSTALL_BIN ${ASSIST_INSTALL_BIN})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ASSIST_RUNTIME_OUTPUT_DIRECTORY})

macro(assist_add_subdirectory)
    _add_subdirectory(${ARGN})
endmacro()

macro(add_subdirectory)
endmacro()

macro(assist_create_plugin)
endmacro()

set(Boost_FOUND TRUE)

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
    get_property(AUTOLOAD GLOBAL PROPERTY ${ARGV0}_AUTOLOAD)

    if ("${AUTOLOAD}" STREQUAL "")
        file(REMOVE ${ASSIST_INSTALL_LIBS}/autoload/lib${ARGV0}_autoload.so)
    elseif ("NO_AUTO_LOAD" IN_LIST AUTOLOAD)
        file(REMOVE ${ASSIST_INSTALL_LIBS}/autoload/lib${ARGV0}_autoload.so)
    elseif ("PLUGIN_LINK" IN_LIST AUTOLOAD)
        get_target_property(target_type "${ARGV0}" TYPE)
        if (${target_type} STREQUAL "SHARED_LIBRARY")
            add_custom_target(
                ${ARGV0}_LINK_PLUGIN ALL
                COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/cmake-generated/create_assist_link.cmake ${CMAKE_INSTALL_LIBS}/lib${ARGV0}.so
            )

            add_dependencies(${ARGV0}_LINK_PLUGIN ${ARGV0})
        endif()
    else()
        string(REPLACE "-" "::" NAMESPACE ${ARGV0})
        string(REPLACE "." "::" NAMESPACE ${NAMESPACE})

file(WRITE ${CMAKE_BINARY_DIR}/autoload/${ARGV0}_autoload/autoload.cpp
"namespace ${NAMESPACE} { const char * autoload=\"autoload=[${AUTOLOAD}]\"; } ")

file(WRITE ${CMAKE_BINARY_DIR}/autoload/${ARGV0}_autoload/CMakeLists.txt
"_project(${ARGV0}_autoload)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)
_add_library(${ARGV0}_autoload SHARED ${CMAKE_BINARY_DIR}/autoload/${ARGV0}_autoload/autoload.cpp)
target_link_libraries(${ARGV0}_autoload ${ARGV0})

set_target_properties(${ARGV0}_autoload PROPERTIES
ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}/autoload
LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}/autoload
RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN}/autoload)")

    _add_subdirectory(${CMAKE_BINARY_DIR}/autoload/${ARGV0}_autoload ${CMAKE_BINARY_DIR}/autoload/${ARGV0}_autoload/build)
    endif()
endmacro(make_plugin_autoload)

macro(assist_create_config_file)
    get_target_property(PROJECT_INCLUDE ${ARGV0} INCLUDE_DIRECTORIES)
    list(REMOVE_DUPLICATES PROJECT_INCLUDE)

file(APPEND ${ASSIST_BINARY_DIR}/config/${ARGV0}.config.cmake.in "
include_directories(${PROJECT_INCLUDE})
if(NOT TARGET ${ARGV0})
    include(\${CMAKE_CURRENT_LIST_DIR}/${ARGV0}Targets.cmake)
endif()
")

    configure_file(${ASSIST_BINARY_DIR}/config/${ARGV0}.config.cmake.in
                   ${ASSIST_BINARY_DIR}/cmake/${ARGV0}Config.cmake @ONLY)
endmacro(assist_create_config_file)

macro(assist_target_package)
    set_target_properties(${ARGV0} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN})

    #make autoload for the current subdir

    get_property(_AUTOLOAD GLOBAL PROPERTY ${ARGV0}_AUTOLOAD SET)

    if (DEFINED _AUTOLOAD)
        make_plugin_autoload(${ARGV0})
    endif()
endmacro(assist_target_package)

macro(assist_export_package)
    get_target_property(TARGET_TYPE ${ARGV0} TYPE)

    get_target_property(TARGET_INCLUDE ${ARGV0} INCLUDE_DIRECTORIES)
    list(REMOVE_DUPLICATES TARGET_INCLUDE)
    target_include_directories(${ARGV0} INTERFACE ${TARGET_INCLUDE})

    assist_create_config_file(${ARGV0} ${ARGV1})

    install(
        TARGETS ${ARGV0}
        EXPORT ${ARGV0}
    )

    export(
        EXPORT ${ARGV0}
        FILE "${ASSIST_BINARY_DIR}/cmake/${ARGV0}Targets.cmake"
    )

    assist_target_package(${ARGV0})
endmacro(assist_export_package)
