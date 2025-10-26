
set(ASSIST_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install)
set(ASSIST_INSTALL_LIBS ${CMAKE_BINARY_DIR}/install/lib)
set(ASSIST_INSTALL_BIN ${CMAKE_BINARY_DIR}/install/bin)
set(ASSIST_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/bin)

set(CMAKE_INSTALL_PREFIX ${ASSIST_INSTALL_PREFIX})
set(CMAKE_INSTALL_LIBS ${ASSIST_INSTALL_LIBS})
set(CMAKE_INSTALL_BIN ${ASSIST_INSTALL_BIN})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ASSIST_RUNTIME_OUTPUT_DIRECTORY})

set(SOFA_ALLOW_FETCH_DEPENDENCIES ON CACHE INTERNAL "")

file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/placeholders)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/config)

function(assist_set_global_property PROP VALUE)
    set_property(GLOBAL PROPERTY ${PROP} "${VALUE}")
endfunction()

function(assist_append_global_property PROP VALUE)
    assist_get_global_property(${PROP})
    list(APPEND ${PROP} "${VALUE}")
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

function(assist_is_system_library TARGET_NAME OUT_VAR)
    if("${TARGET_NAME}" STREQUAL "")
        set(${OUT_VAR} FALSE PARENT_SCOPE)
        return()
    endif()

    if (TARGET "${TARGET_NAME}")
        get_target_property(TYPE "${ARGV0}" TYPE)

        if (${TYPE} STREQUAL "INTERFACE_LIBRARY")
            set(${OUT_VAR} TRUE PARENT_SCOPE)
            return()
        else()
            get_property(_isImported TARGET ${TARGET_NAME} PROPERTY IMPORTED)
            if (_isImported)
                set(${OUT_VAR} TRUE PARENT_SCOPE)
                return()
            else()
                set(${OUT_VAR} FALSE PARENT_SCOPE)
                return()
            endif()
        endif()
    endif()

    if(EXISTS "${TARGET_NAME}")
        set(${OUT_VAR} TRUE PARENT_SCOPE)
        return()
    endif()

    string(REGEX REPLACE "^.*::" "" clean_name "${TARGET_NAME}")
    find_library(FINDLIB_${clean_name} NAMES "${clean_name}" QUIET)
    if(FINDLIB_${clean_name})
        set(${OUT_VAR} TRUE PARENT_SCOPE)
        return()
    endif()

    # message("NOT FOUND ON SYSTEM : ${TARGET_NAME} => ${clean_name}")
    set(${OUT_VAR} FALSE PARENT_SCOPE)
endfunction()

macro(target_link_libraries TARGET_NAME)
    if (TARGET "${TARGET_NAME}")
        get_property(_isImported TARGET ${TARGET_NAME} PROPERTY IMPORTED)

        if (_isImported)
            _target_link_libraries(${TARGET_NAME} ${ARGN})
        else()
            set(LINK_NOW "")
            assist_get_target_property(${TARGET_NAME} TARGET_LINK)

            set(LINK_ARGS "${ARGN}")
            set(TYPE "PUBLIC")
            foreach(DEP IN LISTS LINK_ARGS)
                if("${DEP}" MATCHES "PRIVATE|PUBLIC|INTERFACE|SHARED")
                    # list(APPEND LINK_NOW "${DEP}")
                    set(TYPE "${DEP}")
                else()
                    assist_is_system_library("${DEP}" IS_SYSTEM)
                    if(IS_SYSTEM)
                        # Si c'est une target IMPORTED ou une librairie système, on peut lier tout de suite
                        list(APPEND LINK_NOW "${DEP}")
                    else()
                        # Sinon on la stocke pour activation future
                        list(APPEND TARGET_LINK "${DEP}")
                    endif()
                endif()
            endforeach()

            # Appliquer les liens systèmes / importés immédiatement
            if(LINK_NOW)
                _target_link_libraries(${TARGET_NAME} ${TYPE} ${LINK_NOW})
            endif()

            assist_set_target_property(${TARGET_NAME} TARGET_LINK "${TARGET_LINK}")
        endif()
    else()
        _target_link_libraries(${TARGET_NAME} ${ARGN})
    endif()
endmacro()


macro(add_library)
    if("${ARGN}" MATCHES "IMPORTED|ALIAS")
        _add_library(${ARGN})
        assist_append_global_property(ASSIST_IMPORTED_TARGET "${ARGV0}")
    else()
        message("[${ARGV0}]")
        _add_library(${ARGN})

        assist_get_global_property(ASSIST_FIND_PACKAGE)
        assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)

        assist_set_target_property(${ARGV0} FIND_PACKAGE "${ASSIST_FIND_PACKAGE}")
        assist_set_target_property(${ARGV0} ACTIVATION_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")

        assist_append_global_property(ASSIST_BUILD_TARGET "${ARGV0}")
    endif()
endmacro()

macro(add_executable)
    if("${ARGN}" MATCHES "IMPORTED|ALIAS")
        _add_executable(${ARGN})
        assist_append_global_property(ASSIST_IMPORTED_TARGET "${ARGV0}")
    else()
        message("[${ARGV0}]")
        _add_executable(${ARGN})


        assist_get_global_property(ASSIST_FIND_PACKAGE)
        assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)

        assist_set_target_property(${ARGV0} FIND_PACKAGE "${ASSIST_FIND_PACKAGE}")
        assist_set_target_property(${ARGV0} ACTIVATION_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")

        assist_append_global_property(ASSIST_BUILD_TARGET "${ARGV0}")
    endif()
endmacro()

macro(find_package)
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
    else()
    # Vérifier si le répertoire est déjà enregistré
    # assist_find_global_property(ASSIST_DIRECTORIES "${PLUGIN_PATH}" idx)
    # if(idx EQUAL -1)
        assist_set_global_property(ASSIST_FIND_PACKAGE "")
        get_build_path(${PLUGIN_PATH} BUILD_PATH)
        _add_subdirectory(${PLUGIN_PATH} ${BUILD_PATH})
    # endif()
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
    # list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/lib/cmake")
    # list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/cmake/Modules/)
    # list(APPEND CMAKE_MODULE_PATH ${PLUGIN_PATH}/Sofa/framework/Config/cmake/Modules)
    set(metis_FIND_VERSION_EXACT FALSE)

    # set(SOFA_PLUGIN_DIR "${CMAKE_BINARY_DIR}/install/lib" CACHE INTERNAL "")
    # set(SOFA_SOURCE_DIR ${PLUGIN_PATH} CACHE INTERNAL "")

    # file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Compat)
    # file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/include/Sofa.Component.Compat)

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

macro(write_config_in_file)
    get_target_property(_PROJECT_INCLUDE ${ARGV0} INCLUDE_DIRECTORIES)
    assist_get_target_property(${ARGV0} FIND_PACKAGE)

    set(CONFIG_FILE ${CMAKE_BINARY_DIR}/config/${ARGV0}Config.cmake)

file(WRITE ${CONFIG_FILE}
"# ========================================
# Auto-generated by assist_prebuild.cmake
# Do not edit manually
# ========================================

#This file is automatically generated do not modify it
# CMake package configuration file for the plugin
")

foreach(package IN LISTS FIND_PACKAGE)
    file(APPEND ${CONFIG_FILE} "find_package(${package})\n")
endforeach()

if(NOT _PROJECT_INCLUDE STREQUAL "_PROJECT_INCLUDE-NOTFOUND")
    file(APPEND ${CONFIG_FILE} "include_directories(${_PROJECT_INCLUDE})")
endif()

file(APPEND ${CONFIG_FILE} "
if(NOT TARGET ${ARGV0})
    include(${CMAKE_CURRENT_BINARY_DIR}/targets/${ARGV0}Targets.cmake)
endif()
")
endmacro()



macro(assist_target_callback)
    # message("assist_target_callback ${ARGV0}")
endmacro()

macro(sofa_target_callback)
    # message("sofa_target_callback ${ARGV0}")

    # install(TARGETS ${ARGV0} EXPORT ${ARGV0})
    # export(EXPORT ${ARGV0} FILE "${CMAKE_BINARY_DIR}/lib/cmake/${ARGV0}Targets.cmake" )
endmacro()

macro(ros2_target_callback)
    # message("ros2_target_callback ${ARGV0}")
endmacro()

macro(ros2_msgs_target_callback)
    # message("ros2_msgs_target_callback ${ARGV0}")
endmacro()

cmake_policy(SET CMP0079 NEW)

function(assist_activate_target TARGET_NAME)
    # message("ACTIVATE ${TARGET_NAME}")
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)

    assist_get_target_property(${TARGET_NAME} TARGET_LINK)
    if (NOT "${TARGET_LINK}" STREQUAL "")
        cmake_policy(SET CMP0079 NEW)
        get_target_property(TYPE "${TARGET_NAME}" TYPE)
        if(TYPE STREQUAL "INTERFACE_LIBRARY")
            set(TARGET_TYPE "INTERFACE")
        else()
            set(TARGET_TYPE "PUBLIC")
        endif()

        _target_link_libraries(${TARGET_NAME} ${TARGET_TYPE} ${TARGET_LINK})

        # Propagation des include dirs des dépendances
        set(INCLUDE_DIR_DEPENDENCIES "")
        foreach(DEP IN LISTS TARGET_LINK)
            get_target_property(TYPE "${DEP}" TYPE)
            if(TYPE STREQUAL "INTERFACE_LIBRARY")
                get_target_property(DEP_INCLUDES ${DEP} INTERFACE_INCLUDE_DIRECTORIES)
            else()
                get_target_property(DEP_INCLUDES ${DEP} INCLUDE_DIRECTORIES)
            endif()
            if(DEP_INCLUDES)
                list(APPEND INCLUDE_DIR_DEPENDENCIES "${DEP_INCLUDES}")
            endif()
        endforeach()

        if (NOT "${INCLUDE_DIR_DEPENDENCIES}" STREQUAL "")
            list(REMOVE_DUPLICATES INCLUDE_DIR_DEPENDENCIES)
            target_include_directories(${TARGET_NAME} ${TARGET_TYPE} "${INCLUDE_DIR_DEPENDENCIES}")
        endif()
    endif()

    write_config_in_file(${TARGET_NAME})
    install(TARGETS ${TARGET_NAME} EXPORT ${TARGET_NAME})
    export(EXPORT ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/targets/${TARGET_NAME}Targets.cmake")
    set_target_properties(${TARGET_NAME} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN})

    assist_get_target_property(${TARGET_NAME} ACTIVATION_CALLBACK)

    if (NOT "${ACTIVATION_CALLBACK}" STREQUAL "")
        cmake_language(CALL ${ACTIVATION_CALLBACK} ${TARGET_NAME})
    endif()
endfunction()
# ------------------------------------------------------------
# Fonction : assist_write_internal_dependencies
# ------------------------------------------------------------
function(assist_build_tree)
    message("==============================")
    assist_get_global_property(ASSIST_BUILD_TARGET)
    # message("BUILD : ${ASSIST_BUILD_TARGET}")

    cmake_policy(SET CMP0076 NEW)

    foreach(TARGET_NAME IN LISTS ASSIST_BUILD_TARGET)
        assist_get_target_property(${TARGET_NAME} TARGET_LINK)
        assist_set_target_property(${TARGET_NAME} MISSING_DEPENDENCIES "${TARGET_LINK}")
        # message("${TARGET_NAME} MISSING_DEPENDENCIES ${TARGET_LINK}")
    endforeach()

    set(NEW_ITERATION TRUE)
    while(NEW_ITERATION)
        set(NEW_ITERATION FALSE)
        set(ACTIVATE_TARGET "")

        # 1) Chercher les targets activables
        foreach(TARGET_NAME IN LISTS ASSIST_BUILD_TARGET)
            assist_get_target_property(${TARGET_NAME} MISSING_DEPENDENCIES)

            if("${MISSING_DEPENDENCIES}" STREQUAL "")
                list(APPEND ACTIVATE_TARGET "${TARGET_NAME}")
                set(NEW_ITERATION TRUE)
            endif()
        endforeach()

        # 2) Activer les targets trouvées
        foreach(TARGET_NAME IN LISTS ACTIVATE_TARGET)
            # message(">> ACTIVATING ${TARGET_NAME}")
            assist_activate_target(${TARGET_NAME})

            # 3) Retirer cette target des deps restantes
            foreach(OTHER_TARGET IN LISTS ASSIST_BUILD_TARGET)
                if(NOT OTHER_TARGET STREQUAL TARGET_NAME)
                    assist_get_target_property(${OTHER_TARGET} MISSING_DEPENDENCIES)

                    list(REMOVE_ITEM MISSING_DEPENDENCIES "${TARGET_NAME}")
                    assist_set_target_property(${OTHER_TARGET} MISSING_DEPENDENCIES "${MISSING_DEPENDENCIES}")
                endif()
            endforeach()

            # 4) Retirer de la liste à traiter
            list(REMOVE_ITEM ASSIST_BUILD_TARGET "${TARGET_NAME}")
        endforeach()
    endwhile()

    foreach(TARGET_NAME IN LISTS ASSIST_BUILD_TARGET)
        assist_get_target_property(${TARGET_NAME} MISSING_DEPENDENCIES)
        file(WRITE "${CMAKE_BINARY_DIR}/placeholders/${TARGET_NAME}_Disable.cpp" "//This target is disabled with dependencies ${MISSING_DEPENDENCIES}")
        set_property(TARGET ${TARGET_NAME} PROPERTY SOURCES "${CMAKE_BINARY_DIR}/placeholders/${TARGET_NAME}_Disable.cpp")
        set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL TRUE)
        message("${TARGET_NAME} disabled due to missing dependencies : ${MISSING_DEPENDENCIES}")
    endforeach()
endfunction()

# Appel automatique
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL assist_build_tree)
