# ============================================================
#  Assist build orchestration entry point
#
# ============================================================

set(ASSIST_BUILD_PATH "${CMAKE_BINARY_DIR}/build")

set(ASSIST_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install)
set(ASSIST_INSTALL_LIBS ${CMAKE_BINARY_DIR}/install/lib)
set(ASSIST_INSTALL_BIN ${CMAKE_BINARY_DIR}/install/bin)
set(ASSIST_INSTALL_PLUGINS ${CMAKE_BINARY_DIR}/install/lib/plugins)
set(ASSIST_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/bin)

set(CMAKE_INSTALL_PREFIX ${ASSIST_INSTALL_PREFIX})
set(CMAKE_INSTALL_LIBS ${ASSIST_INSTALL_LIBS})
set(CMAKE_INSTALL_BIN ${ASSIST_INSTALL_BIN})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ASSIST_RUNTIME_OUTPUT_DIRECTORY})

file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/lib/disable_targets)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/lib/assist)
file(MAKE_DIRECTORY ${ASSIST_INSTALL_PLUGINS})

# list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/lib/assist")

macro(add_search_path)
    get_filename_component(FULL_PATH "${ARGV0}" ABSOLUTE)
    set(SEARCH_PATH "${FULL_PATH};${ASSIST_WORK_DIRECTORY}")
    list(REMOVE_DUPLICATES SEARCH_PATH)
    set(ASSIST_WORK_DIRECTORY "${SEARCH_PATH}" CACHE INTERNAL "")
endmacro(add_search_path)

function(get_plugin_path)
    if(EXISTS "${ARGV0}")
        get_filename_component(_abs "${ARGV0}" ABSOLUTE)
        set(PLUGIN_PATH "${_abs}" PARENT_SCOPE)
        return()
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${ARGV0}")
        get_filename_component(_abs "${CMAKE_CURRENT_SOURCE_DIR}/${ARGV0}" ABSOLUTE)
        set(PLUGIN_PATH "${_abs}" PARENT_SCOPE)
        return()
    elseif(EXISTS "${CMAKE_CURRENT_LIST_DIR}/${ARGV0}")
        get_filename_component(_abs "${CMAKE_CURRENT_LIST_DIR}/${ARGV0}" ABSOLUTE)
        set(PLUGIN_PATH "${_abs}" PARENT_SCOPE)
        return()
    else()
        foreach(DIR_TEST IN LISTS ASSIST_WORK_DIRECTORY)
            if(EXISTS "${DIR_TEST}/${ARGV0}")
                get_filename_component(_abs "${DIR_TEST}/${ARGV0}" ABSOLUTE)
                set(PLUGIN_PATH "${_abs}" PARENT_SCOPE)
                return()
            endif()
        endforeach()
    endif()
    set(PLUGIN_PATH "" PARENT_SCOPE)
endfunction(get_plugin_path)

function(get_build_path)
    string(REPLACE "${CMAKE_SOURCE_DIR}/" "" RELATIVE_PATH ${ARGV0})
    string(REPLACE "${CMAKE_BINARY_DIR}/" "" RELATIVE_PATH ${RELATIVE_PATH})    
    set(BUILD_PATH ${ASSIST_BUILD_PATH}/${RELATIVE_PATH} PARENT_SCOPE)
endfunction(get_build_path)

# ============================================================
# Macros stubs pour analyse
# ============================================================
# Wrapper macro to set boolean value to a variable
macro(setAssistOption name value)
    set(${name} "${value}" CACHE BOOL "" FORCE)
    #message("${name} ${value}")
endmacro()

macro(setAssistPath name value)
    set(${name} "${value}" CACHE PATH "" FORCE)
    #message("${name} ${value}")
endmacro()

macro(setAssistString name value)
    set(${name} "${value}" CACHE STRING "" FORCE)
    #message("${name} ${value}")
endmacro()

macro(setAssistFilePath name value)
    set(${name} "${value}" CACHE FILEPATH "" FORCE)
    #message("${name} ${value}")
endmacro()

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

############################################################

function(assist_sort_dependency TARGET_NAME DEP INTERNAL_LINK_VAR LINK_NOW_VAR)
    # 1) Cas 1 : la target existe sous ce nom
    if(TARGET "${DEP}")
        get_property(IS_IMPORTED TARGET "${DEP}" PROPERTY IMPORTED)
        if(IS_IMPORTED)
            assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES ${DEP})
            # message("    [SYSTEM ${DEP}] ==> TARGET")
            list(APPEND ${LINK_NOW_VAR} "${DEP}")
            set(${LINK_NOW_VAR} "${${LINK_NOW_VAR}}" PARENT_SCOPE)
        else()
            assist_append_global_property(ASSIST_BUILDING_DEPENDENCIES ${DEP})
            # message("    [INTERN ${DEP}] ==> TARGET")
            list(APPEND ${INTERNAL_LINK_VAR} "${DEP}")
            set(${INTERNAL_LINK_VAR} "${${INTERNAL_LINK_VAR}}" PARENT_SCOPE)
        endif()
        return()
    endif()

    assist_find_global_property(ASSIST_IMPORTED_DEPENDENCIES "${DEP}" IDX_IMPORTED)
    if (NOT IDX_IMPORTED EQUAL -1)
        # message("    [SYSTEM ${DEP}] ==> ASSIST_IMPORTED_DEPENDENCIES : ${IDX_IMPORTED}")
        list(APPEND ${LINK_NOW_VAR} "${DEP}")
        set(${LINK_NOW_VAR} "${${LINK_NOW_VAR}}" PARENT_SCOPE)
        return()
    endif()

    assist_find_global_property(ASSIST_BUILDING_DEPENDENCIES "${DEP}" IDX_BUILDING)
    if (NOT IDX_BUILDING EQUAL -1)
        # message("    [INTERN ${DEP}] ==> ASSIST_BUILDING_DEPENDENCIES : ${IDX_BUILDING}")
        list(APPEND ${INTERNAL_LINK_VAR} "${DEP}")
        set(${INTERNAL_LINK_VAR} "${${INTERNAL_LINK_VAR}}" PARENT_SCOPE)
        return()
    endif()

    # 0) Cas 0 : real file
    if(EXISTS "${DEP}")
        assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES ${DEP})
        # message("    [SYSTEM ${DEP}] ==> FILE")
        list(APPEND ${LINK_NOW_VAR} "${DEP}")
        set(${LINK_NOW_VAR} "${${LINK_NOW_VAR}}" PARENT_SCOPE)
        return()
    endif()
    
    # # 2) Cas 2 : tester namespace:: des target importe
    string(REGEX REPLACE "^.*::" "" NAME_CLEAN "${DEP}")
    # string(TOLOWER "${NAME_CLEAN}" NAME_CLEAN_MIN)
    # assist_find_global_property(ASSIST_IMPORTED_TARGET "${NAME_CLEAN_MIN}" IDX)
    # if (NOT IDX EQUAL -1)
    #     message("    [SYSTEM ${DEP}] ==> NAMSPACE")
    #     assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES ${DEP})
    #     list(APPEND ${LINK_NOW_VAR} "${DEP}")
    #     set(${LINK_NOW_VAR} "${${LINK_NOW_VAR}}" PARENT_SCOPE)
    #     return()
    # endif()

    # 3) Cas 3 : find_library → système
    unset(FINDLIB CACHE)
    find_library(FINDLIB NAMES "${NAME_CLEAN}" QUIET NO_CMAKE_INSTALL_PREFIX)
    if(FINDLIB)
        # message("    [SYSTEM ${DEP}] ==> FIND_LIBRARY ${FINDLIB}")
        assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES ${NAME_CLEAN})
        list(APPEND ${LINK_NOW_VAR} "${DEP}")
        set(${LINK_NOW_VAR} "${${LINK_NOW_VAR}}" PARENT_SCOPE)
        return()
    endif()

    # 4) Sinon → interne
    # message("    [INTERN ${DEP}] ==> NOT FOUND")
    assist_append_global_property(ASSIST_BUILDING_DEPENDENCIES ${DEP})
    list(APPEND ${INTERNAL_LINK_VAR} "${DEP}")
    set(${INTERNAL_LINK_VAR} "${${INTERNAL_LINK_VAR}}" PARENT_SCOPE)
endfunction()

macro(target_link_libraries TARGET_NAME)
    get_property(_isImported TARGET ${TARGET_NAME} PROPERTY IMPORTED)

    if (_isImported)
        _target_link_libraries(${TARGET_NAME} ${ARGN})
    else()
        set(LINK_SYSTEM "")
        set(LINK_BUILD "")
        
        set(LINK_ARGS "${ARGN}")
        set(TYPE "PUBLIC")
        foreach(DEP IN LISTS LINK_ARGS)
            if("${DEP}" MATCHES "PRIVATE|PUBLIC|INTERFACE|SHARED")
                set(TYPE "${DEP}")
            elseif(NOT ${DEP} STREQUAL "")
                assist_sort_dependency("${TARGET_NAME}" "${DEP}" LINK_BUILD LINK_SYSTEM)
            endif()
        endforeach()

        # Appliquer les liens systèmes / importés immédiatement
        if (LINK_SYSTEM)
            _target_link_libraries(${TARGET_NAME} ${TYPE} "${LINK_SYSTEM}")
            # message("   [DEBUG] SYSTEM LINK ${TARGET_NAME} ${TYPE} ${LINK_SYSTEM}")
        endif()
        
        if (LINK_BUILD)
            # message("   [DEBUG] BUILD LINK ${TARGET_NAME} ${LINK_BUILD}")
            assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)
            list(APPEND INTERNAL_LINK "${LINK_BUILD}")
            list(REMOVE_DUPLICATES INTERNAL_LINK)
            assist_set_target_property(${TARGET_NAME} INTERNAL_LINK "${INTERNAL_LINK}")
        endif()        
        
        #Save the real arguments in TARGET_LINK
        string(JOIN " " ARGN_LINE ${ARGN})
        assist_append_target_property(${TARGET_NAME} TARGET_LINK "${ARGN_LINE}")
    endif()
endmacro()

function(print_info MESSAGE NAME MESSAGE_INFO)
    set(max_width 50) # ajuste selon la longueur max de tes noms

    string(LENGTH "${NAME}" name_len)
    math(EXPR pad_len "${max_width} - ${name_len}")
    if(pad_len LESS 1)
        set(pad_len 1)
    endif()

    string(REPEAT " " ${pad_len} padding)

    message("[${MESSAGE} ${NAME}]${padding}${MESSAGE_INFO}")
endfunction()

macro(add_library)
    if("${ARGN}" MATCHES "IMPORTED|ALIAS")
        _add_library(${ARGN})
        assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES "${ARGV0}")
    else()
        print_info("FOUND" ${ARGV0} ${CMAKE_CURRENT_SOURCE_DIR})

        _add_library(${ARGN})
        assist_append_global_property(ASSIST_BUILDING_DEPENDENCIES "${ARGV0}")
        set_property(TARGET ${ARGV0} PROPERTY EXCLUDE_FROM_ALL TRUE)

        assist_get_global_property(ASSIST_FIND_PACKAGE)
        assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)

        assist_set_target_property(${ARGV0} FIND_PACKAGE "${ASSIST_FIND_PACKAGE}")
        assist_set_target_property(${ARGV0} PROJECT "${PROJECT_NAME}")
        assist_set_target_property(${ARGV0} ACTIVATION_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")

        assist_append_global_property(ASSIST_BUILD_TARGET "${ARGV0}")
    endif()
endmacro()

macro(add_executable)
    if("${ARGN}" MATCHES "IMPORTED|ALIAS")
        _add_executable(${ARGN})
        assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES "${ARGV0}")
    else()
        print_info("FOUND" ${ARGV0} ${CMAKE_CURRENT_SOURCE_DIR})

        _add_executable(${ARGN})
        assist_append_global_property(ASSIST_BUILDING_DEPENDENCIES "${ARGV0}")
        set_property(TARGET ${ARGV0} PROPERTY EXCLUDE_FROM_ALL TRUE)

        assist_get_global_property(ASSIST_FIND_PACKAGE)
        assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)

        assist_set_target_property(${ARGV0} FIND_PACKAGE "${ASSIST_FIND_PACKAGE}")
        assist_set_target_property(${ARGV0} PROJECT "${PROJECT_NAME}")
        assist_set_target_property(${ARGV0} ACTIVATION_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")

        assist_append_global_property(ASSIST_BUILD_TARGET "${ARGV0}")
    endif()
endmacro()

macro(find_package)
    
    string(JOIN " " ARGN_LINE ${ARGN})
    assist_append_global_property(ASSIST_FIND_PACKAGE "${ARGN_LINE}")
    
    if (NOT TARGET ${ARGV0})
        set(args "${ARGN}")
        list(TRANSFORM args REPLACE "REQUIRED" "QUIET")
        _find_package(${args})
    endif()

    # if(NOT ${ARGV0}_FOUND)
    #     assist_append_global_property(ASSIST_MISSING_FIND_PACKAGE "${ARGV0}")
    # endif()
endmacro()

# macro(project)
    # _project(${ARGN})
    # cmake_policy(SET CMP0146 OLD)
# endmacro()

# --- surcharge globale (remplacer les macros originales) ---
macro(install)
    # set(PARAMS "${ARGN}")
    # foreach(ARG IN LISTS PARAMS)
    #     if(TARGET "${ARG}")  # seulement les vraies targets CMake
    #         message("SCRIPT INSTALL ${ARGN}")
    #         assist_append_global_property(ASSIST_INSTALLED_TARGETS "${ARG}")
    #     endif()
    # endforeach()
    # _install(${ARGN})
endmacro()

macro(export)
    # set(PARAMS "${ARGN}")
    # foreach(ARG IN LISTS PARAMS)
    #     if(TARGET "${ARG}")  # seulement les vraies targets CMake
    #         message("SCRIPT EXPORT ${ARGN}")
    #         assist_append_global_property(ASSIST_INSTALLED_TARGETS "${ARG}")
    #     endif()
    # endforeach()
    # _export(${ARGN})
endmacro()

macro(assist_ignore_target)
    assist_append_global_property(ASSIST_IGNORE_TARGET "${ARGN}")
endmacro()

macro(assist_ignore_directory)
    assist_append_global_property(ASSIST_IGNORE_DIRECTORY "${ARGN}")
endmacro()


# ============================================================
# Redéfinition générique de add_subdirectory
# ============================================================
macro(add_subdirectory)
    assist_set_global_property(ASSIST_FIND_PACKAGE "")
    _add_subdirectory(${ARGN})            
    assist_set_global_property(ASSIST_FIND_PACKAGE "")
endmacro()

macro(assist_add_subdirectory)
    get_plugin_path(${ARGV0} PLUGIN_PATH)
    if(NOT EXISTS ${PLUGIN_PATH})
        message("Error : ${ARGV0} not found in search path :
            -${CMAKE_CURRENT_SOURCE_DIR}
            -${CMAKE_CURRENT_LIST_DIR}")
    else()
        set(KEEP TRUE)
        assist_get_global_property(ASSIST_IGNORE_DIRECTORY)
        foreach(IGNORE_PATTERN IN LISTS ASSIST_IGNORE_DIRECTORY)
            # Échapper les caractères regex spéciaux
            string(REGEX REPLACE "([\\.\\+\\^\\$\\|\\(\\)\\[\\]\\{\\}])" "\\\\\\1" ESCAPED_PATTERN "${IGNORE_PATTERN}")
            # Transformer * en .*
            string(REPLACE "*" ".*" REGEX_PATTERN "${ESCAPED_PATTERN}")
            if(PLUGIN_PATH MATCHES "^${REGEX_PATTERN}$")
                set(KEEP FALSE)
                break()
            endif()
        endforeach()

        if(KEEP)
            get_build_path(${PLUGIN_PATH} BUILD_PATH)            
            add_subdirectory(${PLUGIN_PATH} ${BUILD_PATH})            
        endif()
    endif()
    assist_set_global_property(ASSIST_FIND_PACKAGE "")
endmacro()

macro(add_assist_plugin)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "assist_target_callback")
    assist_add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endmacro()

macro(assist_create_plugin TARGET_NAME)
    assist_append_global_property(ASSIST_PLUGINS "${TARGET_NAME}")
endmacro()

macro(assist_create_autoload TARGET_NAME)
    assist_append_global_property(ASSIST_AUTOLOAD "${TARGET_NAME}")
    # file(APPEND "${ASSIST_INSTALL_LIBS}/_autoload" "${TARGET_NAME}:${ARGN}\n")
endmacro()

macro(write_config_in_file)
    get_target_property(_PROJECT_INCLUDE ${ARGV0} INCLUDE_DIRECTORIES)
    assist_get_target_property(${ARGV0} FIND_PACKAGE)

    set(CONFIG_FILE ${CMAKE_BINARY_DIR}/lib/assist/${ARGV0}Config.cmake)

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
    include(\${CMAKE_CURRENT_LIST_DIR}/${ARGV0}Targets.cmake)
endif()
")
endmacro()

# cmake_policy(SET CMP0079 NEW)

function(assist_target_link_library TARGET_NAME)
    assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)

    if (NOT "${INTERNAL_LINK}" STREQUAL "")
        cmake_policy(SET CMP0079 NEW) # target_link will be call outside of the directory where the target has been create ! we need to activate this policy
        
        get_target_property(TYPE "${TARGET_NAME}" TYPE)
        if(TYPE STREQUAL "INTERFACE_LIBRARY")
            set(TARGET_TYPE "INTERFACE")
        else()
            set(TARGET_TYPE "PUBLIC")
        endif()
        
        # assist_get_target_property(${TARGET_NAME} TARGET_LINK)
        # get_target_property(_check_internal_link ${TARGET_NAME} LINK_LIBRARIES)
        # message("   [DEBUG] INTERNAL ==> ${INTERNAL_LINK}")
        # message("   [DEBUG] TARGET ==> ${TARGET_LINK}")
        # message("   [DEBUG] CMAKE BEFORE = ${_check_internal_link}")

        _target_link_libraries(${TARGET_NAME} "${TARGET_TYPE}" "${INTERNAL_LINK}")
        
        # get_target_property(_check_internal_link ${TARGET_NAME} LINK_LIBRARIES)
        # message("   [DEBUG] CMAKE AFTER = ${_check_internal_link}")

        ##Now we propagate include dirs as the library may have internal dependencies that are not visible here 
        ##in this cas, camake keeps pointer on the these internal libraries (previously activated" that prevent _target_link_library to do the job ! 
        ##In the following code we propagate include_dires manually 
        get_target_property(INCLUDE_DEPENDENCIES_INTERFACE ${TARGET_NAME} INTERFACE_INCLUDE_DIRECTORIES)
        get_target_property(INCLUDE_DEPENDENCIES_TARGET ${TARGET_NAME} INCLUDE_DIRECTORIES)
        set(DIR_DEPENDENCIES "${INCLUDE_DEPENDENCIES_INTERFACE};${INCLUDE_DEPENDENCIES_TARGET}")

        # message("   * ${DIR_DEPENDENCIES}")

        foreach(DEP IN LISTS INTERNAL_LINK)
            if(TARGET "${DEP}")
                get_target_property(DEP_TYPE "${DEP}" TYPE)
                get_target_property(DEP_INCLUDES_INTERFACE ${DEP} INTERFACE_INCLUDE_DIRECTORIES)
                get_target_property(DEP_INCLUDES_TARGET ${DEP} INCLUDE_DIRECTORIES)
                
                list(APPEND DIR_DEPENDENCIES "${DEP_INCLUDES_INTERFACE}")
                list(APPEND DIR_DEPENDENCIES "${DEP_INCLUDES_TARGET}")
            endif()
        endforeach()
                
        list(REMOVE_DUPLICATES DIR_DEPENDENCIES)
                
        set(INCLUDE_DIR_DEPENDENCIES "")              
        foreach(inc IN LISTS DIR_DEPENDENCIES)
            if(NOT inc MATCHES "-NOTFOUND")
                if(inc MATCHES "^\\$<.+>$")
                    # Déjà une expression génératrice => on l'ajoute telle quelle
                    list(APPEND INCLUDE_DIR_DEPENDENCIES "${inc}")
                else()                            
                    # Chemin absolu ?
                    if(IS_ABSOLUTE "${inc}")
                        string(FIND "${inc}" "${CMAKE_SOURCE_DIR}" _found)
                        if(NOT _found EQUAL -1)                            
                            # Chemin sous le projet => utiliser BUILD_INTERFACE
                            list(APPEND INCLUDE_DIR_DEPENDENCIES "$<BUILD_INTERFACE:${inc}>")
                        else()
                            string(FIND "${inc}" "${CMAKE_BINARY_DIR}" _found)
                            if(NOT _found EQUAL -1)                            
                                list(APPEND INCLUDE_DIR_DEPENDENCIES "$<BUILD_INTERFACE:${inc}>")
                            else()                            
                                # Chemin externe => pas de BUILD_INTERFACE
                                list(APPEND INCLUDE_DIR_DEPENDENCIES "${inc}")
                            endif()
                        endif()
                    else()
                        # Chemin relatif non supporté pour BUILD_INTERFACE => convertir en absolu
                        get_filename_component(abs_inc "${inc}" ABSOLUTE)
                        list(APPEND INCLUDE_DIR_DEPENDENCIES "$<BUILD_INTERFACE:${abs_inc}>")
                    endif()
                endif()
            endif()
        endforeach()

        # foreach(inc IN LISTS INCLUDE_DIR_DEPENDENCIES)
        #     message("   - ${inc}")
        # endforeach()
       
        if(NOT "${INCLUDE_DIR_DEPENDENCIES}" STREQUAL "")
            list(REMOVE_DUPLICATES INCLUDE_DIR_DEPENDENCIES)
            list(FILTER INCLUDE_DIR_DEPENDENCIES EXCLUDE REGEX ".*-NOTFOUND")
            target_include_directories(${TARGET_NAME} ${TARGET_TYPE} ${INCLUDE_DIR_DEPENDENCIES})
        endif()
    endif()
endfunction()


macro(assist_activate_default_callback TARGET_NAME)
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)
    
    assist_target_link_library(${TARGET_NAME})    

    assist_find_global_property(ASSIST_PLUGINS "${TARGET_NAME}" IDX_PLUGIN)
    if (NOT IDX_PLUGIN EQUAL -1)
        set(TARGET_FILE "$<TARGET_FILE:${TARGET_NAME}>")
        set(SYMLINK_FILE "${ASSIST_INSTALL_PLUGINS}/${TARGET_NAME}")

        # Définir la custom target
        add_custom_target(${TARGET_NAME}_LINK_PLUGIN ALL
            COMMAND ${CMAKE_COMMAND} -E create_symlink "${TARGET_FILE}" "${SYMLINK_FILE}"
            COMMENT "Creating symbolic link ${SYMLINK_FILE} -> ${TARGET_FILE}"
        )
        add_dependencies(${TARGET_NAME}_LINK_PLUGIN ${TARGET_NAME})
    endif()

    assist_find_global_property(ASSIST_AUTOLOAD "${TARGET_NAME}" IDX_AUTOLOAD)
    if (NOT IDX_AUTOLOAD EQUAL -1)
        assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)
        file(APPEND "${ASSIST_INSTALL_LIBS}/_autoload" "${TARGET_NAME}:${INTERNAL_LINK}\n")
    endif()
    
    write_config_in_file(${TARGET_NAME})

#    _install(TARGETS ${TARGET_NAME} EXPORT ${TARGET_NAME})
    _export(TARGETS ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Targets.cmake")
    
    set_target_properties(${TARGET_NAME} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN})
endmacro()

macro(assist_target_callback TARGET_NAME)
#     # message("assist_target_callback ${ARGV0} ${${ARGV0}_SOURCE_DIR}")
#     file(GLOB_RECURSE ASSIST_FILES
#         "${${ARGV0}_SOURCE_DIR}/*.flow"
#         "${${ARGV0}_SOURCE_DIR}/*.flow.view"
#         "${${ARGV0}_SOURCE_DIR}/*.md"
#         "${${ARGV0}_SOURCE_DIR}/*.py"
#     )
# 
#     # Récupérer les sources existantes de la target
#     get_target_property(PROPERTY_SOURCES ${ARGV0} SOURCES)
#     if(NOT PROPERTY_SOURCES)
#         set(PROPERTY_SOURCES "")
#     endif()
#     
#     set(TARGET_SOURCES "${PROPERTY_SOURCES};${ASSIST_FILES}")
#     list(REMOVE_DUPLICATES TARGET_SOURCES)
#     set_property(TARGET ${ARGV0} PROPERTY SOURCES ${TARGET_SOURCES})
#     set_source_files_properties("${ASSIST_FILES}" PROPERTIES HEADER_FILE_ONLY TRUE)

    # assist_get_target_property(${TARGET_NAME} MISSING_FIND_PACKAGE)
    # foreach(MISSING_PACKAGE IN LISTS MISSING_FIND_PACKAGE)
    #     assist_find_global_property(ASSIST_BUILD_TARGET ${MISSING_PACKAGE} IDX)
    #     if (IDX EQUAL -1)
    #         message("   - MISSING PACKAGE : ${MISSING_PACKAGE}")
    #     endif()
    # endforeach()
    
    assist_activate_default_callback(${TARGET_NAME})
endmacro()


# # Collecte récursive de fichiers dans une liste de répertoires
# function(add_documentation_files)
#     # Tous les autres arguments sont les répertoires
#     set(_dirs ${ARGN})
# 
#     # Extensions à inclure
#     set(_exts "flow" "py" "scn" "md")
# 
#     # Normaliser les chemins
#     set(_norm_dirs "")
#     foreach(d ${_dirs})
#         get_filename_component(_abs "${d}" ABSOLUTE)
#         list(APPEND _norm_dirs "${_abs}")
#     endforeach()
# 
#     # Éliminer les sous-répertoires inclus dans d'autres
#     set(_filtered_dirs "")
#     foreach(d ${_norm_dirs})
#         set(_is_sub FALSE)
#         foreach(p ${_norm_dirs})
#             if(NOT d STREQUAL p AND d MATCHES "^${p}(/|$)")
#                 set(_is_sub TRUE)
#                 break()
#             endif()
#         endforeach()
#         if(NOT _is_sub)
#             list(APPEND _filtered_dirs "${d}")
#         endif()
#     endforeach()
# 
#     # Recherche récursive de fichiers
#     set(_all_files "")
#     foreach(d ${_filtered_dirs})
#         foreach(ext ${_exts})
#             file(GLOB_RECURSE _tmp "${d}/*.${ext}")
#             list(APPEND _all_files ${_tmp})
#         endforeach()
#     endforeach()
# 
#     add_library(Assist_Examples INTERFACE ${_all_files})
#     set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL TRUE)
#     set_source_files_properties("${_all_files}" PROPERTIES HEADER_FILE_ONLY TRUE)
#     
#     # Supprimer doublons éventuels
#     # list(REMOVE_DUPLICATES _all_files)
# 
#     # # Retour dans la variable de sortie
#     # set(${out_var} "${_all_files}" PARENT_SCOPE)
#     
#     
#     #     # message("assist_target_callback ${ARGV0} ${${ARGV0}_SOURCE_DIR}")
# #     file(GLOB_RECURSE ASSIST_FILES
# #         "${${ARGV0}_SOURCE_DIR}/*.flow"
# #         "${${ARGV0}_SOURCE_DIR}/*.flow.view"
# #         "${${ARGV0}_SOURCE_DIR}/*.md"
# #         "${${ARGV0}_SOURCE_DIR}/*.py"
# #     )
# # 
# #     # Récupérer les sources existantes de la target
# #     get_target_property(PROPERTY_SOURCES ${ARGV0} SOURCES)
# #     if(NOT PROPERTY_SOURCES)
# #         set(PROPERTY_SOURCES "")
# #     endif()
# #     
# #     set(TARGET_SOURCES "${PROPERTY_SOURCES};${ASSIST_FILES}")
# #     list(REMOVE_DUPLICATES TARGET_SOURCES)
# #     set_property(TARGET ${ARGV0} PROPERTY SOURCES ${TARGET_SOURCES})
# #     set_source_files_properties("${ASSIST_FILES}" PROPERTIES HEADER_FILE_ONLY TRUE)
# endfunction()


function(add_documentation_files TARGET_NAME)
    set(_dirs ${ARGN})

    # Extensions à inclure
    set(_exts "flow" "py" "scn" "md")

    # Normaliser les chemins
    set(_norm_dirs "")
    foreach(d ${_dirs})
        get_filename_component(_abs "${d}" ABSOLUTE)
        list(APPEND _norm_dirs "${_abs}")
    endforeach()

    # Éliminer les sous-répertoires inclus dans d'autres
    set(_filtered_dirs "")
    foreach(d ${_norm_dirs})
        set(_is_sub FALSE)
        foreach(p ${_norm_dirs})
            if(NOT d STREQUAL p AND d MATCHES "^${p}(/|$)")
                set(_is_sub TRUE)
                break()
            endif()
        endforeach()
        if(NOT _is_sub)
            list(APPEND _filtered_dirs "${d}")
        endif()
    endforeach()

    # Collecte récursive de fichiers
    set(_all_files "")
    foreach(d ${_filtered_dirs})
        foreach(ext ${_exts})
            file(GLOB_RECURSE _tmp "${d}/*.${ext}")
            list(APPEND _all_files ${_tmp})
        endforeach()
    endforeach()
    list(REMOVE_DUPLICATES _all_files)

    # Crée une target CUSTOM visible dans Qt Creator
    add_custom_target(${TARGET_NAME}
        SOURCES ${_all_files}
    )

    # Optionnel : dossier dans IDE
    set_target_properties(${TARGET_NAME} PROPERTIES FOLDER "Documentation")

    # Message debug
    message(STATUS "Collected ${TARGET_NAME} files: ${_all_files}")
endfunction()

# ------------------------------------------------------------
# Fonction : assist_write_internal_dependencies
# ------------------------------------------------------------
function(assist_build_tree)
    message("==============================")
    cmake_policy(SET CMP0076 NEW)
        
    file(WRITE "${ASSIST_INSTALL_LIBS}/_autoload" "")

    assist_get_global_property(ASSIST_BUILD_TARGET)
    assist_get_global_property(ASSIST_IGNORE_TARGET)
    
    set(ACTIVABLE_TARGETS "")
    set(IGNORE_TARGETS "")
    set(ACTIVATED_TARGETS "")
    
    foreach(TARGET_NAME IN LISTS ASSIST_BUILD_TARGET)
        set(KEEP TRUE)
        foreach(IGNORE_PATTERN IN LISTS ASSIST_IGNORE_TARGET)
            # Échapper les caractères regex spéciaux
            string(REGEX REPLACE "([\\.\\+\\^\\$\\|\\(\\)\\[\\]\\{\\}])" "\\\\\\1" ESCAPED_PATTERN "${IGNORE_PATTERN}")
            # Transformer * en .*
            string(REPLACE "*" ".*" REGEX_PATTERN "${ESCAPED_PATTERN}")
            if(TARGET_NAME MATCHES "^${REGEX_PATTERN}$")
                assist_set_target_property(${TARGET_NAME} MISSING_DEPENDENCIES "The plugin has been desactivate by assist_ignore(${IGNORE_PATTERN}).")
                set(KEEP FALSE)
                break()
            endif()
        endforeach()
    
        if(KEEP)
            assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)
            assist_set_target_property(${TARGET_NAME} MISSING_DEPENDENCIES "${INTERNAL_LINK}")
            list(APPEND ACTIVABLE_TARGETS "${TARGET_NAME}")
        else()
            list(APPEND IGNORE_TARGETS "${TARGET_NAME}")
        endif()
    endforeach()

    set(NEW_ITERATION TRUE)
    while(NEW_ITERATION)
        set(NEW_ITERATION FALSE)
        set(ACTIVATE_TARGET "")

        # 1) Chercher les targets activables
        foreach(TARGET_NAME IN LISTS ACTIVABLE_TARGETS)
            assist_get_target_property(${TARGET_NAME} MISSING_DEPENDENCIES)

            if("${MISSING_DEPENDENCIES}" STREQUAL "")
                list(APPEND ACTIVATE_TARGET "${TARGET_NAME}")
                set(NEW_ITERATION TRUE)
            endif()
        endforeach()

        # 2) Activer les targets trouvées
        foreach(TARGET_NAME IN LISTS ACTIVATE_TARGET)            
            assist_get_target_property(${TARGET_NAME} ACTIVATION_CALLBACK)
            
            if (ACTIVATION_CALLBACK)
                print_info("ACTIVATE" ${TARGET_NAME} "${ACTIVATION_CALLBACK}")
                cmake_language(CALL ${ACTIVATION_CALLBACK} ${TARGET_NAME})    
            else()
                print_info("ACTIVATE" ${TARGET_NAME} "DEFAULT_CALLBACK")
                assist_activate_default(${TARGET_NAME})
            endif()

            # 3) Retirer cette target des deps restantes
            foreach(OTHER_TARGET IN LISTS ACTIVABLE_TARGETS)
                if(NOT OTHER_TARGET STREQUAL TARGET_NAME)
                    assist_get_target_property(${OTHER_TARGET} MISSING_DEPENDENCIES)

                    set(NEW_DEPS "")
                    foreach(DEP IN LISTS MISSING_DEPENDENCIES)
                        # On supprime DEP si c'est exactement TARGET_NAME
                        # ou si c'est namespace::TARGET_NAME
                        string(REGEX REPLACE "(.*::)?${TARGET_NAME}$" "" DEP_CLEAN "${DEP}")
                        if(NOT DEP_CLEAN STREQUAL "")
                            list(APPEND NEW_DEPS "${DEP}")
                        endif()
                    endforeach()

                    assist_set_target_property(${OTHER_TARGET} MISSING_DEPENDENCIES "${NEW_DEPS}")
                endif()
            endforeach()

            # 4) Retirer de la liste à traiter
            list(APPEND ACTIVATED_TARGETS "${TARGET_NAME}")
            list(REMOVE_ITEM ACTIVABLE_TARGETS "${TARGET_NAME}")
        endforeach()
    endwhile()

    ##All the target that were not activated are ignored
    list(APPEND IGNORE_TARGETS "${ACTIVABLE_TARGETS}")
    list(REMOVE_ITEM IGNORE_TARGETS "")

    foreach(TARGET_NAME IN LISTS IGNORE_TARGETS)
        if (NOT "${TARGET_NAME}" STREQUAL "")
            assist_get_target_property("${TARGET_NAME}" MISSING_DEPENDENCIES)
            file(WRITE "${CMAKE_BINARY_DIR}/lib/disable_targets/${TARGET_NAME}_Disable.cpp" "//The target ${TARGET_NAME} is disabled due to missing dependencies :\n")
            foreach(DEP IN LISTS MISSING_DEPENDENCIES)
                file(APPEND "${CMAKE_BINARY_DIR}/lib/disable_targets/${TARGET_NAME}_Disable.cpp" "//   - ${DEP}\n")
            endforeach()
            set_property(TARGET ${TARGET_NAME} PROPERTY SOURCES "${CMAKE_BINARY_DIR}/lib/disable_targets/${TARGET_NAME}_Disable.cpp")
            set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL TRUE)
            # message("[NOT ACTIVATED ${TARGET_NAME} : ${MISSING_DEPENDENCIES}]")

            # Changer le dossier QtCreator / IDE pour regrouper les targets désactivées
            # set_property(TARGET ${TARGET_NAME} PROPERTY FOLDER "${CMAKE_BINARY_DIR}/lib/disable_targets")
        endif()
    endforeach()
            
    # ------------------------------------------------------------
    # Clean libraries/plugins qui ne sont pas activées
    # ------------------------------------------------------------
    file(GLOB_RECURSE ALL_PREV_LIBS
            "${ASSIST_INSTALL_LIBS}/*.so"
            "${ASSIST_INSTALL_LIBS}/*.a"
            "${ASSIST_INSTALL_LIBS}/plugins/*.so"
            "${CMAKE_BINARY_DIR}/lib/assist/*Config.cmake"
            "${CMAKE_BINARY_DIR}/lib/assist/*Targets.cmake"
            "${CMAKE_BINARY_DIR}/lib/disable_targets/*.cpp"
            )

    list(REMOVE_ITEM ALL_PREV_LIBS "${ASSIST_INSTALL_LIBS}/_autoload")

    # Récupérer les fichiers activés avec chemin complet
    foreach(TARGET_NAME IN LISTS ACTIVATED_TARGETS)
        if(TARGET ${TARGET_NAME})
            list(REMOVE_ITEM ALL_PREV_LIBS "${ASSIST_INSTALL_LIBS}/lib${TARGET_NAME}.so")
            list(REMOVE_ITEM ALL_PREV_LIBS "${ASSIST_INSTALL_LIBS}/lib${TARGET_NAME}.a")
            list(REMOVE_ITEM ALL_PREV_LIBS "${ASSIST_INSTALL_LIBS}/plugins/lib${TARGET_NAME}.so")
            list(REMOVE_ITEM ALL_PREV_LIBS "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
            list(REMOVE_ITEM ALL_PREV_LIBS "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Targets.cmake")
        endif()
    endforeach()

    foreach(TARGET_NAME IN LISTS IGNORE_TARGETS)
        list(REMOVE_ITEM ALL_PREV_LIBS "${CMAKE_BINARY_DIR}/lib/disable_targets/${TARGET_NAME}_Disable.cpp")
    endforeach()


    foreach(FILE IN LISTS ALL_PREV_LIBS)
        file(REMOVE ${ALL_PREV_LIBS})
        message("[Clean ${FILE}]")
    endforeach()

    message("==============================")
    list(LENGTH ACTIVATED_TARGETS NUM_ACTIVATED)
    message("${NUM_ACTIVATED} targets were successfully activated.")
    
    list(LENGTH IGNORE_TARGETS IGNORE_SIZE)
    if (NOT IGNORE_SIZE EQUAL 0)
        message("${IGNORE_SIZE} target were not activated (see ${CMAKE_BINARY_DIR}/lib/disable_targets/ for more informations)")
    endif()
    
    message("==============================")
    
    set(SOURCES_DOC "")
    foreach(TARGET_NAME IN LISTS ACTIVATED_TARGETS)
        list(APPEND SOURCES_DOC ${${TARGET_NAME}_SOURCE_DIR})
    endforeach()
    add_documentation_files(Assist_Examples ${SOURCES_DOC})
endfunction()

# Appel automatique
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL assist_build_tree)
