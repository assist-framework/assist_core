# ============================================================
# assist_prebuild_simple_generic.cmake
# ============================================================

set(ASSIST_BINARY_DIR "${CMAKE_BINARY_DIR}/assist")

set(ASSIST_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install)
set(ASSIST_INSTALL_LIBS ${CMAKE_BINARY_DIR}/install/lib)
set(ASSIST_INSTALL_BIN ${CMAKE_BINARY_DIR}/install/bin)
set(ASSIST_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/install/bin)

set(CMAKE_INSTALL_PREFIX ${ASSIST_INSTALL_PREFIX})
set(CMAKE_INSTALL_LIBS ${ASSIST_INSTALL_LIBS})
set(CMAKE_INSTALL_BIN ${ASSIST_INSTALL_BIN})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ASSIST_RUNTIME_OUTPUT_DIRECTORY})

set(ASSIST_WORK_DIRECTORY "" CACHE INTERNAL "")

list(APPEND CMAKE_PREFIX_PATH "${ASSIST_BINARY_DIR}/cmake")

list(APPEND ASSIST_PATH "")
list(APPEND ASSIST_MODULE "")
list(APPEND ASSIST_SOURCES "")

set(ASSIST_DIRECTORIES "" CACHE INTERNAL "")


# ============================================================
# Variables globales pour suivi des targets
# ============================================================
set(ASSIST_TARGETS "Threads::Threads" CACHE INTERNAL "List of all assist targets")
set(ASSIST_BUILD_TARGETS "" CACHE INTERNAL "List of all assist targets")

set(ASSIST_ADD_DIRECTORY "_add_subdirectory")


# Set policy CMP0069 to NEW to avoid the error
if(POLICY CMP0069)
    cmake_policy(SET CMP0069 NEW)
endif()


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

macro(assist_create_plugin)
endmacro()

macro(assist_create_autoload)
endmacro()

macro(add_subdirectory_target)
endmacro()

# macro(include_directories)
#     set(ASSIST_CURRENT_INCLUDE_DIRS "${ASSIST_CURRENT_INCLUDE_DIRS};${ARGN}")
#     _include_directories(${ARGN})
# endmacro()

# macro(target_include_directories target)
#     set(args ${ARGN})
#     list(REMOVE_ITEM args "${ARGV0}")
#     list(REMOVE_ITEM args "SHARED")
#     list(REMOVE_ITEM args "UNKNOWN")
#     list(REMOVE_ITEM args "STATIC")
#     list(REMOVE_ITEM args "PUBLIC")
#     list(REMOVE_ITEM args "INTERFACE")
#
#     # Appel réel sur la target
#     include_directories(${args})
# endmacro()

macro(target_include_directories target)
    set(args ${ARGN})
    list(REMOVE_ITEM args "${ARGV0}")

    string(REPLACE "SHARED" "INTERFACE" args "${args}")
    string(REPLACE "UNKNOWN" "INTERFACE" args "${args}")
    string(REPLACE "STATIC" "INTERFACE" args "${args}")
    string(REPLACE "PUBLIC" "INTERFACE" args "${args}")

    if(NOT "${args}" MATCHES "INTERFACE")
        # On retire le premier argument des args_fixed pour insérer INTERFACE après
        set(args "INTERFACE ${args}")
    endif()

    # Appel réel sur la target
    _target_include_directories(${ARGV0} ${args})
endmacro()

macro(cuda_include_directories)
    include_directories(${ARGN})
endmacro()

macro(set_target_properties)
endmacro()

macro(target_compile_options)
endmacro()

macro(set_property)
endmacro()

macro(sofa_create_package_with_targets)
endmacro()

macro(sofa_install_libraries)
endmacro()

macro(sofa_add_targets_to_package)
endmacro()

macro(sofa_install_git_infos)
endmacro()

macro(install)
endmacro()

macro(export)
endmacro()

macro(configure_file)
endmacro()

macro(configure_package_config_file)
endmacro()

macro(write_basic_package_version_file filename)
endmacro()

macro(target_sources)
endmacro()

macro(add_custom_target)
endmacro()

macro(make_plugin_link)
endmacro()

macro(cuda_add_cublas_to_target)
endmacro()

macro(target_compile_definitions)
endmacro()

macro(target_compile_features)
endmacro()

macro(target_link_options)
endmacro()

macro(setRos2Distrib)
endmacro()

macro(set_colcon_var)
endmacro()

macro(get_target_property)
endmacro()

macro(target_link_directories)
endmacro()

# macro(cmake_language)
#     if("${ARGN}" MATCHES "buildTreeDep")
#         _cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL buildTreeDep)
#     endif()
# endmacro()

# macro(target_link_options)
# endmacro()

# macro(get_target_property result target property)
#     set(${result} "INTERFACE_LIBRARY" PARENT_SCOPE)
# endmacro()

# macro(target_compile_features)
# endmacro()
#
# macro(target_compile_definitions)
# endmacro()


##CUDA
macro(try_compile)
endmacro()

macro(enable_language)
endmacro()

macro(project)
    set(PROJECT ${ARGN})

     # Supprimer les mots-clés usuels
    list(REMOVE_ITEM PROJECT "CUDA")

    set(ASSIST_CURRENT_FIND_PACKAGE "")

    _project(${PROJECT})
endmacro()

macro(include)
    if(NOT "${ARGN}" MATCHES "SofaMacrosInstall")
        _include(${ARGN})
    endif()
endmacro()

#No need to get files at this stage ===> accelerate cmake...
macro(file)
    if(NOT "${ARGN}" MATCHES "GLOB_RECURSE")
        _file(${ARGN})
    endif()
endmacro()

function(list_append_unique var item)
    list(FIND ${var} "${item}" _index)
    if(_index EQUAL -1)
        list(APPEND ${var} "${item}")
        set(${var} "${${var}}" CACHE INTERNAL "")
    endif()
endfunction()

macro(find_package)
    set(pkg_name "${ARGV0}")

    string(JOIN " " ARGN_LINE ${ARGN})
    set(ASSIST_CURRENT_FIND_PACKAGE "${ASSIST_CURRENT_FIND_PACKAGE}\nfind_package(${ARGN_LINE})")

    if(NOT "${ARGN}" MATCHES "CUDA")
        # Vérifie si ce package est déjà une cible build
        list(FIND ASSIST_TARGETS "${pkg_name}" _found)
        if(_found EQUAL -1)
            # Sinon on continue normalement pour ajouter les libs system
            set(DEPENDENCIES ${ARGN})


            # Supprime "REQUIRED" et force le mode QUIET
            list(REMOVE_ITEM DEPENDENCIES "${pkg_name}")
            list(REMOVE_ITEM DEPENDENCIES "REQUIRED")
            list(REMOVE_ITEM DEPENDENCIES "QUIET")
            list(APPEND DEPENDENCIES QUIET)

            # string(REPLACE "REQUIRED" "QUIET" DEPENDENCIES "${DEPENDENCIES}")
            # message("DO FIND PACKAGE ${pkg_name} ${DEPENDENCIES}")
            _find_package(${pkg_name} ${DEPENDENCIES})
        endif()
    endif()
endmacro()

set(Boost_FOUND TRUE)
macro(write_config_in_file)
    get_property(GLOBAL_INCLUDES DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY INCLUDE_DIRECTORIES)
    # message("Global include dirs: ${GLOBAL_INCLUDES}")

file(WRITE ${ASSIST_BUILD}/cmake/config/${ARGV0}.config.cmake.in "
# ========================================
# Auto-generated by assist_prebuild.cmake
# Do not edit manually
# ========================================

#This file is automatically generated do not modify it
# CMake package configuration file for the plugin
@PACKAGE_GUARD@
@PACKAGE_INIT@

${ASSIST_CURRENT_FIND_PACKAGE}

include_directories(${GLOBAL_INCLUDES})
if(NOT TARGET ${ARGV0})
    include(\${CMAKE_CURRENT_LIST_DIR}/${ARGV0}Targets.cmake)
endif()
")
endmacro()

# ============================================================
# Stubs pour add_library, add_executable, etc.
# ============================================================
macro(add_fake_library)
    set(target_name ${ARGV0})

    # Ne rien faire si la target existe déjà (sous son nom réel ou safe)
    if(NOT TARGET ${target_name})
        set(ASSIST_TARGETS "${ASSIST_TARGETS};${target_name}" CACHE INTERNAL "")

        if("${ARGN}" MATCHES "IMPORTED")
            if("${ARGN}" MATCHES "SHARED|INTERFACE|UNKNOWN|STATIC")
                _add_library(${ARGN})
            endif()
        else()
            set(${target_name}_SOURCE "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL "")
            set(${target_name}_DEPENDENCIES "" CACHE INTERNAL "")
            set(${target_name}_ADDDIR ${ASSIST_ADD_DIRECTORY} CACHE INTERNAL "List of all assist targets")

            message("Add Build : ${target_name}")

            write_config_in_file(${target_name})
            _add_library(${target_name} INTERFACE)

            set_target_properties(${target_name} PROPERTIES EXCLUDE_FROM_ALL 1 EXCLUDE_FROM_DEFAULT_BUILD 1)
        endif()
    endif()
endmacro()

macro(target_link_libraries)
    # Normaliser le nom de la target
    set(target_name ${ARGV0})

    # Récupérer les dépendances
    # Supprimer les mots-clés usuels et l’argument target original
    set(DEPENDENCIES_RAW ${ARGN})
    list(REMOVE_ITEM DEPENDENCIES_RAW "PRIVATE" "PUBLIC" "INTERFACE" "SHARED")
    list(REMOVE_ITEM DEPENDENCIES_RAW ${ARGV0})

    set(ASSIST_BUILD_TARGETS "${ASSIST_BUILD_TARGETS};${target_name}" CACHE INTERNAL "")

    # Stocker la liste normalisée pour la target
    set(${target_name}_DEPENDENCIES "${DEPENDENCIES_RAW}" CACHE INTERNAL "")
endmacro()


macro(add_library)
    add_fake_library(${ARGN})
endmacro()

macro(add_executable)
    add_fake_library(${ARGN})
endmacro()

macro(cuda_add_library)
    add_fake_library(${ARGN})
endmacro()
#
macro(cuda_add_executable)
    add_fake_library(${ARGN})
endmacro()

macro(colcon_link_libraries)
    add_fake_library(${ARGN})
endmacro()

# ============================================================
# Gestion simple des chemins de plugins
# ============================================================
macro(add_search_path)
    get_filename_component(FULL_PATH "${ARGV0}" ABSOLUTE)
    set(SEARCH_PATH "${FULL_PATH};${ASSIST_WORK_DIRECTORY}")
    list(REMOVE_DUPLICATES SEARCH_PATH)
    set(ASSIST_WORK_DIRECTORY "${SEARCH_PATH}" CACHE INTERNAL "")
endmacro(add_search_path)

function(get_plugin_path)
    if(EXISTS "${ARGV0}")
        set(PLUGIN_PATH ${ARGV0} PARENT_SCOPE)
        return()
    elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${ARGV0}")
        set(PLUGIN_PATH ${CMAKE_CURRENT_SOURCE_DIR}/${ARGV0} PARENT_SCOPE)
        return()
    elseif(EXISTS "${CMAKE_CURRENT_LIST_DIR}/${ARGV0}")
        set(PLUGIN_PATH ${CMAKE_CURRENT_LIST_DIR}/${ARGV0} PARENT_SCOPE)
        return()
    else()
        foreach(DIR_TEST IN LISTS ASSIST_WORK_DIRECTORY)
            if(EXISTS "${DIR_TEST}/${ARGV0}")
                set(PLUGIN_PATH ${DIR_TEST}/${ARGV0} PARENT_SCOPE)
                return()
            endif()
        endforeach()
    endif()
    set(PLUGIN_PATH "" PARENT_SCOPE)
endfunction(get_plugin_path)

function(get_build_path)
    string(REPLACE "$ENV{HOME}/" "" RELATIVE_PATH ${ARGV0})
    set(BUILD_PATH ${ASSIST_BINARY_DIR}/${RELATIVE_PATH} PARENT_SCOPE)
endfunction(get_build_path)

# ============================================================
# Redéfinition générique de add_subdirectory
# ============================================================
macro(add_subdirectory)
    get_plugin_path(${ARGV0} PLUGIN_PATH)
    if(NOT EXISTS ${PLUGIN_PATH})
        message("Error : ${ARGV0} not found in search path :
            -${CMAKE_CURRENT_SOURCE_DIR}
            -${CMAKE_CURRENT_LIST_DIR}
            -${ASSIST_WORK_DIRECTORY}")
        return()
    endif()

    # Vérifier si le répertoire est déjà enregistré
    list(FIND ASSIST_DIRECTORIES "${PLUGIN_PATH}" idx)
    if(idx EQUAL -1)
        # Ajouter à la liste globale des répertoires
        list(APPEND ASSIST_DIRECTORIES "${PLUGIN_PATH}")
        set(ASSIST_DIRECTORIES "${ASSIST_DIRECTORIES}" CACHE INTERNAL "")

        if ("${ARGV1}" STREQUAL "")
            get_build_path(${PLUGIN_PATH} BUILD_PATH)
        else()
            set(BUILD_PATH ${ARGV1})
        endif()

        string(REPLACE "/" "_" PLUGIN_VARIABLE ${PLUGIN_PATH})

        _add_subdirectory(${PLUGIN_PATH} ${BUILD_PATH})
    endif()
endmacro()

# ============================================================
# Wrapper pour add_assist_plugin
# ============================================================
macro(add_assist_plugin)
    set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
    set(ASSIST_ADD_DIRECTORY "add_assist_plugin")
    add_subdirectory(${ARGN})
    set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
endmacro()

macro(add_sofa)
    set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
    set(ASSIST_ADD_DIRECTORY "add_sofa")
    add_subdirectory(${ARGN})
    set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
endmacro()

macro(add_sofa_plugin)
    set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
    set(ASSIST_ADD_DIRECTORY "add_sofa_plugin")
    add_subdirectory(${ARGN})
    set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
endmacro()

macro(add_ros2_plugin)
    set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
    set(ASSIST_ADD_DIRECTORY "add_ros2_plugin")
    add_subdirectory(${ARGN})
    set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
endmacro()

macro(add_ros2_plugin_msgs)
    set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
    set(ASSIST_ADD_DIRECTORY "add_ros2_plugin_msgs")
    add_subdirectory(${ARGN})
    set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
endmacro()

macro(add_subdirectory_target)
    set(OLD_ADD_DIR ${ASSIST_ADD_DIRECTORY})
    set(ASSIST_ADD_DIRECTORY "add_subdirectory_target")
    add_subdirectory(${ARGN})
    set(ASSIST_ADD_DIRECTORY ${OLD_ADD_DIR})
endmacro()


# ------------------------------------------------------------
# Vérifie si une target existe dans ASSIST_TARGETS
# ------------------------------------------------------------
macro(dep_exists dep out_var)
    string(REGEX REPLACE "^.*::" "" dep_clean "${dep}")
    set(found FALSE)
    foreach(t IN LISTS ASSIST_TARGETS)
        string(REGEX REPLACE "^.*::" "" t_clean "${t}")
        if("${dep_clean}" STREQUAL "${t_clean}")
            set(found TRUE)
            break()
        endif()
    endforeach()
    set(${out_var} ${found})
endmacro()

# ------------------------------------------------------------
# Étape 1 : Nettoyer et filtrer les dépendances internes et externes
# ------------------------------------------------------------
macro(clean_dependencies)
    foreach(t IN LISTS ASSIST_BUILD_TARGETS)
        set(${t}_INTERNAL_DEPS "")
        set(${t}_EXTERNAL_MISSING "")

        set(dep_val "${${t}_DEPENDENCIES}")
        set(internal_deps "")
        set(external_missing "")

        foreach(dep IN LISTS dep_val)
            list(FIND ASSIST_TARGETS "${dep}" _is_known)
            if(_is_known EQUAL -1)
                set(found_dep FALSE)
                if(TARGET "${dep}" OR EXISTS "${dep}")
                    set(found_dep TRUE)
                endif()
                if(NOT found_dep)
                    string(REGEX REPLACE "^.*::" "" clean_dep "${dep}")
                    find_library(FINDLIB_${clean_dep} NAMES "${clean_dep}" QUIET)
                    if(FINDLIB_${clean_dep})
                        set(found_dep TRUE)
                    endif()
                endif()
                if(NOT found_dep)
                    list(APPEND external_missing "${dep}")
                endif()
            else()
                list(APPEND internal_deps "${dep}")
            endif()
        endforeach()

        list(REMOVE_DUPLICATES internal_deps)
        list(REMOVE_DUPLICATES external_missing)

        set(${t}_INTERNAL_DEPS "${internal_deps}")
        set(${t}_EXTERNAL_MISSING "${external_missing}")
    endforeach()
endmacro()

# ------------------------------------------------------------
# Étape 2 : Tri topologique
# ------------------------------------------------------------
macro(topological_sort sorted_targets_var cannot_build_var)
    set(sorted_targets "")
    set(remaining_targets "${ASSIST_BUILD_TARGETS}")
    set(cannot_build "")

    # message("INCLUDED TARGETS : ${ASSIST_BUILD_TARGETS}")

    while(remaining_targets)
        set(ready_targets "")
        foreach(t IN LISTS remaining_targets)
            set(external_miss "${${t}_EXTERNAL_MISSING}")
            if(external_miss)
                list(APPEND cannot_build "${t}")
                continue()
            endif()

            set(all_deps_ready TRUE)
            foreach(dep IN LISTS ${t}_INTERNAL_DEPS)
                list(FIND sorted_targets "${dep}" _is_done)
                list(FIND ASSIST_BUILD_TARGETS "${dep}" _is_buildable)
                if(_is_done EQUAL -1 AND _is_buildable GREATER -1)
                    set(all_deps_ready FALSE)
                    break()
                endif()
            endforeach()

            if(all_deps_ready)
                list(APPEND ready_targets "${t}")
            endif()
        endforeach()

        list(REMOVE_DUPLICATES ready_targets)

        if(NOT ready_targets)
            break()
        endif()

        foreach(rt IN LISTS ready_targets)
            list(FIND sorted_targets "${rt}" _already)
            if(_already EQUAL -1)
                list(APPEND sorted_targets "${rt}")
            endif()
            list(REMOVE_ITEM remaining_targets "${rt}")
        endforeach()
    endwhile()

    set(${sorted_targets_var} "${sorted_targets}" PARENT_SCOPE)
    set(${cannot_build_var} "${cannot_build}" PARENT_SCOPE)
endmacro()

# ------------------------------------------------------------
# Étape 3 : Raison des échecs
# ------------------------------------------------------------
macro(determine_missing_reasons remaining_targets_var cannot_build_var)
    set(cannot_build "${${cannot_build_var}}")
    foreach(t IN LISTS ${remaining_targets_var})
        set(reason "")
        set(internal_missing "")

        foreach(dep IN LISTS ${t}_INTERNAL_DEPS)
            list(FIND ASSIST_TARGETS "${dep}" _is_known)
            if(_is_known EQUAL -1)
                list(APPEND internal_missing "${dep}")
            else()
                list(FIND sorted_targets "${dep}" _is_done)
                list(FIND ASSIST_BUILD_TARGETS "${dep}" _is_buildable)
                if(_is_done EQUAL -1 AND _is_buildable GREATER -1)
                    list(APPEND internal_missing "${dep}")
                endif()
            endif()
        endforeach()

        set(external_missing "${${t}_EXTERNAL_MISSING}")

        if(internal_missing)
            list(REMOVE_DUPLICATES internal_missing)
            string(REPLACE ";" ", " internal_str "${internal_missing}")
            set(reason "depends on unresolved internal targets: ${internal_str}")
        elseif(external_missing)
            list(REMOVE_DUPLICATES external_missing)
            string(REPLACE ";" ", " external_str "${external_missing}")
            set(reason "missing external dependencies: ${external_str}")
        else()
            set(reason "possible cyclic dependency")
        endif()

        set(${t}_MISSING_REASON "${reason}")
        list(APPEND cannot_build "${t}")
    endforeach()

    list(REMOVE_DUPLICATES cannot_build)
    set(${cannot_build_var} "${cannot_build}" PARENT_SCOPE)
endmacro()

# ------------------------------------------------------------
# Étape 4 : Affichage final
# ------------------------------------------------------------
macro(print_build_summary sorted_targets_var cannot_build_var)
    set(sorted_targets "${${sorted_targets_var}}")
    set(cannot_build "${${cannot_build_var}}")

    message("")
    message("✅ Buildable targets in dependency order:")
    message("----------------------------------------")
    if(sorted_targets)
        foreach(t IN LISTS sorted_targets)
            set(deps "${${t}_INTERNAL_DEPS}")
            if(deps)
                list(REMOVE_DUPLICATES deps)
                string(REPLACE ";" ", " deps_str "${deps}")
            else()
                set(deps_str "(none)")
            endif()
            message("  ${t} -> ${deps_str}")
        endforeach()
    else()
        message("  (none)")
    endif()

    message("")
    message("❌ Targets that CANNOT be built:")
    message("----------------------------------------")
    if(cannot_build)
        foreach(t IN LISTS cannot_build)
            set(reason "${${t}_MISSING_REASON}")
            if(NOT reason)
                set(reason "unknown reason (cycle or missing dep)")
            endif()
            message("  ${t} -> ${reason}")
        endforeach()
    else()
        message("  (none)")
    endif()

    message("")
    message("========================================")
endmacro()


# ------------------------------------------------------------
# Function: assist_clean_old_configs
# Supprime les anciens fichiers *Config.cmake pour les targets inactives
# ------------------------------------------------------------
function(assist_clean_old_configs sorted_targets_var)
    set(sorted_targets "${${sorted_targets_var}}")
    set(CONFIG_DIR "${ASSIST_BUILD}/cmake")

    if(NOT EXISTS "${CONFIG_DIR}")
        return()
    endif()

    file(GLOB OLD_CONFIGS "${CONFIG_DIR}/*Config.cmake")

    foreach(config_file IN LISTS OLD_CONFIGS)
        get_filename_component(config_name "${config_file}" NAME_WE)
        string(REPLACE "Config" "" target_name "${config_name}")

        list(FIND sorted_targets "${target_name}" idx)
        if(idx EQUAL -1)
            file(REMOVE "${config_file}")
            message("🧹 Removed stale config for target: ${target_name}")
        else()

        endif()
    endforeach()

    foreach(t IN LISTS sorted_targets)
        #Generate the config file for built target
        _configure_file(${ASSIST_BUILD}/cmake/config/${t}.config.cmake.in
                        ${ASSIST_BUILD}/cmake/${t}Config.cmake @ONLY)

    endforeach()
endfunction()

# ------------------------------------------------------------
# Macro pour générer le fichier d'add_subdirectory
# ------------------------------------------------------------
macro(write_add_subdirectory_file sorted_targets_var)
    message("========================================")
    message("========  WRITE ASSIST BUILD FILE ======")
    message("========================================")


    file(MAKE_DIRECTORY "${ASSIST_BUILD}/cmake")
    file(MAKE_DIRECTORY "${ASSIST_BUILD}/cmake/config")

    set(sorted_targets "${${sorted_targets_var}}")

    if(NOT ASSIST_BUILD_FILE)
        message(FATAL_ERROR "ASSIST_BUILD_FILE variable is not set")
    endif()

    # Header
    file(WRITE "${ASSIST_BUILD_FILE}" "# ========================================\n")
    file(APPEND "${ASSIST_BUILD_FILE}" "# Auto-generated by assist_prebuild.cmake\n")
    file(APPEND "${ASSIST_BUILD_FILE}" "# Do not edit manually.\n")
    file(APPEND "${ASSIST_BUILD_FILE}" "# ========================================\n\n")

    file(APPEND "${ASSIST_BUILD_FILE}" "# Buildable targets in dependency order:\n")

    foreach(t IN LISTS sorted_targets)
        set(target_path "${${t}_SOURCE}")
        if(NOT target_path)
            file(APPEND "${ASSIST_BUILD_FILE}" "# ⚠️  Skipping target ${t}: no source path found\n")
            continue()
        endif()

        # Actual CMake lines used later
        file(APPEND "${ASSIST_BUILD_FILE}" "${${t}_ADDDIR}(${t} ${target_path})\n")
    endforeach()

    file(APPEND "${ASSIST_BUILD_FILE}" "\n# ========================================\n")
    file(APPEND("${ASSIST_BUILD_FILE}" "# End of generated file\n"))
endmacro()


# ------------------------------------------------------------
# Fonction principale buildTreeDep
# ------------------------------------------------------------
function(buildTreeDep)
    clean_dependencies()
    topological_sort(sorted_targets cannot_build)
    determine_missing_reasons("${ASSIST_BUILD_TARGETS}" cannot_build)
    print_build_summary(sorted_targets cannot_build)

    # Écriture du fichier ADD_SUBDIRECTORY
    assist_clean_old_configs(sorted_targets)
    write_add_subdirectory_file(sorted_targets)
endfunction()

# Appel automatique
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL buildTreeDep)

