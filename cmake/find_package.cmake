set(SOFA_ALLOW_FETCH_DEPENDENCIES ON CACHE INTERNAL "")

file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/placeholders)

function(assist_set_global_property PROP VALUE)
    set_property(GLOBAL PROPERTY ${PROP} "${VALUE}")
endfunction()

function(assist_append_global_property PROP VALUE)
    assist_get_global_property(${PROP})
    list(APPEND ${PROP} "${VALUE}")
    assist_set_global_property(${PROP} "${${PROP}}")
endfunction()

function(assist_append_unique_global_property PROP VALUE)
    assist_get_global_property(${PROP})
    list(APPEND ${PROP} "${VALUE}")
    list(REMOVE_DUPLICATES ${PROP})
    assist_set_global_property(${PROP} "${${PROP}}")
endfunction()

function(assist_find_global_property PROP VALUE IDX)
    assist_get_global_property(${PROP})
    list(FIND ${PROP} "${VALUE}" idx)
    set(${IDX} ${idx} PARENT_SCOPE)
endfunction()

function(assist_get_global_property PROP)
    get_property(OUT_RES GLOBAL PROPERTY ${PROP})
    set(${PROP} "${OUT_RES}" PARENT_SCOPE)
endfunction()

function(assist_set_target_property TARGET PROP VALUE)
    assist_set_global_property(${TARGET}_${PROP} "${VALUE}")
endfunction()

function(assist_get_target_property TARGET PROP)
    get_property(OUT_RES GLOBAL PROPERTY ${TARGET}_${PROP})
    set(${PROP} "${OUT_RES}" PARENT_SCOPE)
endfunction()

function(assist_append_target_property TARGET PROP VALUE)
    assist_get_target_property(${TARGET} ${PROP})
    list(APPEND ${PROP} "${VALUE}")
    assist_set_target_property(${TARGET} ${PROP} "${${PROP}}")
endfunction()

function(assist_append_unique_target_property TARGET PROP VALUE)
    assist_get_target_property(${TARGET} ${PROP})
    list(APPEND ${PROP} "${VALUE}")
    list(REMOVE_DUPLICATES ${PROP})
    assist_set_target_property(${TARGET} ${PROP} "${${PROP}}")
endfunction()


############################################################


macro(target_link_libraries)
    set(DEPENDENCIES_RAW "${ARGN}")
    list(REMOVE_ITEM DEPENDENCIES_RAW "PRIVATE" "PUBLIC" "INTERFACE" "SHARED")
    list(REMOVE_ITEM DEPENDENCIES_RAW ${ARGV0})
    list(REMOVE_DUPLICATES DEPENDENCIES_RAW)
    assist_append_unique_target_property(${ARGV0} DEPENDENCIES "${DEPENDENCIES_RAW}")
endmacro()

macro(add_library)
    if("${ARGN}" MATCHES "IMPORTED|ALIAS|INTERFACE")
        _add_library(${ARGN})
        assist_append_global_property(ASSIST_IMPORTED_TARGET "${ARGV0}")
    else()
        set(SOURCES "${ARGN}")
        list(REMOVE_ITEM SOURCES ${ARGV0})

        set(TYPE "")
        foreach(IT_TYPE STATIC SHARED MODULE OBJECT INTERFACE)
            if("${SOURCES}" MATCHES "${IT_TYPE}")
                list(REMOVE_ITEM SOURCES "${IT_TYPE}")
                list(APPEND TYPE "${IT_TYPE}")
            endif()
        endforeach()

        # Convertir les chemins relatifs en chemins absolus
        set(ABS_SOURCES "")
        foreach(src IN LISTS SOURCES)
            if(IS_ABSOLUTE "${src}")
                list(APPEND ABS_SOURCES "${src}")
            else()
                get_filename_component(src_abs "${CMAKE_CURRENT_SOURCE_DIR}/${src}" ABSOLUTE)
                list(APPEND ABS_SOURCES "${src_abs}")
            endif()
        endforeach()

        message("[${ARGV0} ${TYPE}]")
        _add_library(${ARGV0}_placeholder OBJECT "${ABS_SOURCES}")
        _add_library(${ARGV0} ${TYPE} $<TARGET_OBJECTS:${ARGV0}_placeholder>)

        set_property(TARGET ${ARGV0}_placeholder PROPERTY EXCLUDE_FROM_ALL TRUE)
        set_property(TARGET ${ARGV0} PROPERTY EXCLUDE_FROM_ALL TRUE)

        assist_get_global_property(ASSIST_FIND_PACKAGE)
        assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)

        assist_set_target_property(${ARGV0} FIND_PACKAGE "${ASSIST_FIND_PACKAGE}")
        assist_set_target_property(${ARGV0} ACTIVATION_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")

        assist_append_global_property(ASSIST_BUILD_TARGET "${ARGV0}")
    endif()
endmacro()

macro(add_executable)
    if("${ARGN}" MATCHES "IMPORTED|INTERFACE|ALIAS|OBJECT")
        _add_executable(${ARGN})
        assist_append_global_property(ASSIST_IMPORTED_TARGET "${ARGV0}")
    else()

        set(SOURCES "${ARGN}")
        list(REMOVE_ITEM SOURCES ${ARGV0})

        set(TYPE "")
        foreach(IT_TYPE STATIC SHARED MODULE OBJECT INTERFACE)
            if("${SOURCES}" MATCHES "${IT_TYPE}")
                list(REMOVE_ITEM SOURCES "${IT_TYPE}")
                list(APPEND TYPE "${IT_TYPE}")
            endif()
        endforeach()

        # Convertir les chemins relatifs en chemins absolus
        set(ABS_SOURCES "")
        foreach(src IN LISTS SOURCES)
            if(IS_ABSOLUTE "${src}")
                list(APPEND ABS_SOURCES "${src}")
            else()
                get_filename_component(src_abs "${CMAKE_CURRENT_SOURCE_DIR}/${src}" ABSOLUTE)
                list(APPEND ABS_SOURCES "${src_abs}")
            endif()
        endforeach()

        message("[${ARGV0} ${TYPE}]")
        _add_library(${ARGV0}_placeholder OBJECT ${ABS_SOURCES})
        _add_executable(${ARGV0} ${TYPE} $<TARGET_OBJECTS:${ARGV0}_placeholder>)

        set_property(TARGET ${ARGV0}_placeholder PROPERTY EXCLUDE_FROM_ALL TRUE)
        set_property(TARGET ${ARGV0} PROPERTY EXCLUDE_FROM_ALL TRUE)

        assist_get_global_property(ASSIST_FIND_PACKAGE)
        assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)

        assist_set_target_property(${ARGV0} FIND_PACKAGE "${ASSIST_FIND_PACKAGE}")
        assist_set_target_property(${ARGV0} ACTIVATION_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")

        assist_append_global_property(ASSIST_BUILD_TARGET "${ARGV0}")
    endif()
endmacro()

macro(find_package)
    assist_get_global_property(ASSIST_CURRENT_DIRECTORY)

    string(JOIN " " ARGN_LINE ${ARGV})
    assist_append_global_property(ASSIST_FIND_PACKAGE "${ARGN_LINE}")

    set(args "${ARGV}")
    list(TRANSFORM args REPLACE "REQUIRED" "QUIET")
    _find_package(${args})
endmacro()

macro(project)
    _project(${ARGN})
    cmake_policy(SET CMP0146 OLD)
endmacro()

# ============================================================
# Redéfinition générique de add_subdirectory
# ============================================================
macro(add_subdirectory)
    get_plugin_path(${ARGV0} PLUGIN_PATH)
    if(NOT EXISTS ${PLUGIN_PATH})
        message("Error : ${ARGV0} not found in search path :
            -${CMAKE_CURRENT_SOURCE_DIR}
            -${CMAKE_CURRENT_LIST_DIR}")
        return()
    endif()

    # Vérifier si le répertoire est déjà enregistré
    assist_find_global_property(ASSIST_DIRECTORIES "${PLUGIN_PATH}" idx)
    if(idx EQUAL -1)
        assist_set_global_property(ASSIST_FIND_PACKAGE "")
        get_build_path(${PLUGIN_PATH} BUILD_PATH)
        _add_subdirectory(${PLUGIN_PATH} ${BUILD_PATH})
    endif()
endmacro()

macro(add_assist_plugin)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "assist_target_callback")
    add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endmacro()

macro(add_subdirectory_target)
    add_subdirectory(${ARGN})
endmacro()

macro(add_sofa)
    list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/lib/cmake")
    list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/cmake/Modules/)
    list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/Sofa/framework/Config/cmake/Modules)
    set(metis_FIND_VERSION_EXACT FALSE)

    set(SOFA_PLUGIN_DIR "${CMAKE_BINARY_DIR}/install/lib" CACHE INTERNAL "")
    # set(SOFA_SOURCE_DIR ${PLUGIN_PATH} CACHE INTERNAL "")

    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Compat)
    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Component.Compat)

    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "sofa_target_callback")
    add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endmacro()

macro(add_sofa_plugin)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "sofa_target_callback")
    add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endmacro()

macro(add_ros2_plugin)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "ros2_target_callback")
    add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endmacro()

macro(add_ros2_plugin_msgs)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "ros2_msgs_target_callback")
    add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endmacro()

macro(assist_create_plugin)
endmacro()

macro(assist_create_autoload)
endmacro()

macro(colcon_link_libraries)
endmacro()

macro(add_colcon_cmake)
endmacro()

macro(sofa_find_package)
endmacro()

macro(sofa_create_package_with_targets)
endmacro()

function(assist_is_internal_target TARGET_NAME OUT_VAR)
    if(TARGET_NAME STREQUAL "")
        set(${OUT_VAR} FALSE PARENT_SCOPE)
        return()
    endif()

    if (TARGET "${TARGET_NAME}")
        get_property(_isImported TARGET ${TARGET_NAME} PROPERTY IMPORTED)

        if (_isImported)
            set(${OUT_VAR} TRUE PARENT_SCOPE)
            return()
        else()
            set(${OUT_VAR} FALSE PARENT_SCOPE)
            return()
        endif()
    endif()

    if("${TARGET_NAME}" MATCHES "NOTFOUND")
        set(${OUT_VAR} FALSE PARENT_SCOPE)
        return()
    endif()

    # ##shortcut if it's a build library it is necessary in the dependencies !
    assist_find_global_property(ASSIST_BUILD_TARGETS "${TARGET_NAME}" _idx)
    if(NOT _idx EQUAL -1)
        set(${OUT_VAR} TRUE PARENT_SCOPE)
        return()
    endif()

    assist_find_global_property(ASSIST_IMPORTED_TARGETS "${TARGET_NAME}" _idx)
    if(NOT _idx EQUAL -1)
        set(${OUT_VAR} FALSE PARENT_SCOPE)
        return()
    endif()

    string(REGEX REPLACE "^.*::" "" clean_name "${TARGET_NAME}")

    if(EXISTS "${TARGET_NAME}")
        set(${OUT_VAR} FALSE PARENT_SCOPE)
        return()
    endif()

    find_library(FINDLIB_${clean_name} NAMES "${clean_name}" QUIET)
    if(FINDLIB_${clean_name})
        set(${OUT_VAR} FALSE PARENT_SCOPE)
        return()
    endif()

    # message("NOT FOUND ON SYSTEM : ${TARGET_NAME} => ${clean_name}")
    set(${OUT_VAR} TRUE PARENT_SCOPE)
endfunction()












macro(assist_target_callback)
    message("assist_target_callback ${ARGV0}")
endmacro()

macro(sofa_target_callback)
    message("sofa_target_callback ${ARGV0}")

    get_target_property(INCLUDES ${ARGV0} INCLUDE_DIRECTORIES)
    message("INCLUDE: ${INCLUDES}")

    install(TARGETS ${ARGV0} EXPORT ${ARGV0})
    export(EXPORT ${ARGV0} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${ARGV0}Targets.cmake" )
endmacro()

macro(ros2_target_callback)
    message("ros2_target_callback ${ARGV0}")
endmacro()

macro(ros2_msgs_target_callback)
    message("ros2_msgs_target_callback ${ARGV0}")
endmacro()




# ------------------------------------------------------------
# Fonction : assist_write_internal_dependencies
# ------------------------------------------------------------
function(assist_activate_targets_tree)
    message("==============================")
    assist_get_global_property(ASSIST_BUILD_TARGET)
    # message("BUILD : ${ASSIST_BUILD_TARGET}")

    cmake_policy(SET CMP0076 NEW)
    foreach(TARGET_NAME IN LISTS ASSIST_BUILD_TARGET)
        assist_get_target_property(${TARGET_NAME} DEPENDENCIES)

        # message("DEP ${TARGET_NAME} : ${DEPENDENCIES}")
        if ("${DEPENDENCIES}" STREQUAL "")
            # message("ACTIVATE ${TARGET_NAME}")
            # assist_get_target_property(${TARGET_NAME} SOURCES)
            # assist_get_target_property(${TARGET_NAME} TYPE)
            # assist_get_target_property(${TARGET_NAME} INCLUDE_DIRECTORIES)
            # message("SOURCES of ${TARGET_NAME} ${SOURCES}")

            # message("ACTIVATE ${TARGET_NAME} :: ${INCLUDE_DIRECTORIES}")

            set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)
            set_property(TARGET ${TARGET_NAME}_placeholder PROPERTY EXCLUDE_FROM_ALL FALSE)

            assist_get_target_property(${TARGET_NAME} ACTIVATION_CALLBACK)

            if (NOT "${ACTIVATION_CALLBACK}" STREQUAL "")
                cmake_language(CALL ${ACTIVATION_CALLBACK} ${TARGET_NAME})
            endif()

            # set_property(TARGET ${TARGET_NAME}_placeholder PROPERTY _ORIGINAL_TYPE ${TYPE})
            # set_property(TARGET ${TARGET_NAME}_placeholder PROPERTY SOURCES "")
            # target_sources(${TARGET_NAME}_placeholder PUBLIC ${SOURCES})

            # set_property(TARGET ${TARGET_NAME}_placeholder PROPERTY INCLUDE_DIRECTORIES "${INCLUDE_DIRECTORIES}")
            # target_include_directories(${TARGET_NAME}_placeholder PUBLIC "${INCLUDE_DIRECTORIES}")
            # target_include_directories(${TARGET_NAME} PUBLIC "${INCLUDE_DIRECTORIES}")
            # get_target_property(INCLUDES ${TARGET_NAME} INCLUDE_DIRECTORIES)
            # message("INCLUDE: ${INCLUDES}")


            # install(TARGETS ${TARGET_NAME} EXPORT ${TARGET_NAME})
            # export(EXPORT ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${ARGV0}Targets.cmake" )

        else()

        endif()
    endforeach()
endfunction()

# Appel automatique
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL assist_activate_targets_tree)
