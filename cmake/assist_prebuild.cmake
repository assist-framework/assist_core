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


# ============================================================
# Variables globales pour suivi des targets
# ============================================================
if(NOT DEFINED ASSIST_TARGETS)
    set(ASSIST_TARGETS "" CACHE INTERNAL "List of all assist targets")
endif()

# ============================================================
# Macros stubs pour analyse
# ============================================================
macro(setAssistString)
endmacro()

macro(assist_create_plugin)
endmacro()

macro(assist_create_autoload)
endmacro()

macro(add_subdirectory_target)
endmacro()

macro(cuda_include_directories)
endmacro()

macro(set_target_properties)
endmacro()

macro(target_compile_options)
endmacro()

macro(set_property)
endmacro()

macro(find_package)
endmacro()

macro(target_include_directories)
endmacro()

macro(target_sources)
endmacro()

macro(add_custom_target)
endmacro()

macro(setAssistOption)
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

set(Boost_FOUND TRUE)
# ============================================================
# Stubs pour add_library, add_executable, etc.
# ============================================================
macro(add_fake_library)
    set(target_name ${ARGV0})

    # Toujours enregistrer la target dans ASSIST_TARGETS
    set(ASSIST_TARGETS "${ASSIST_TARGETS};${target_name}" CACHE INTERNAL "")
    set(${target_name}_SOURCE "${CMAKE_CURRENT_LIST_DIR}" CACHE INTERNAL "")
    set(${target_name}_DEPENDENCIES "" CACHE INTERNAL "")

    # Créer la target seulement si elle n'existe pas déjà
    if(NOT TARGET ${target_name})
        string(REPLACE "::" "_" safe_target_name "${target_name}")
        _add_library(${safe_target_name} INTERFACE)
    endif()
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

macro(cuda_add_executable)
    add_fake_library(${ARGN})
endmacro()

macro(colcon_link_libraries)
    add_fake_library(${ARGN})
endmacro()

macro(add_ros2_plugin_msgs)
    # add_fake_library(${ARGN})
endmacro()

macro(target_link_libraries)
    set(target_name ${ARGV0})

    set(DEPENDENCIES ${ARGN})
    list(REMOVE_ITEM DEPENDENCIES ${ARGV0}) # Remove the plugin itself
    list(REMOVE_ITEM DEPENDENCIES "PRIVATE") # Remove the plugin itself
    list(REMOVE_ITEM DEPENDENCIES "PUBLIC") # Remove the plugin itself
    list(REMOVE_ITEM DEPENDENCIES "INTERFACE") # Remove the plugin itself
    list(REMOVE_ITEM DEPENDENCIES "SHARED") # Remove the plugin itself

    set(${target_name}_DEPENDENCIES "${DEPENDENCIES}" CACHE INTERNAL "")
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

    if ("${ARGV1}" STREQUAL "")
        get_build_path(${PLUGIN_PATH} BUILD_PATH)
    else()
        set(BUILD_PATH ${ARGV1})
    endif()

    string(REPLACE "/" "_" PLUGIN_VARIABLE ${PLUGIN_PATH})

    _add_subdirectory(${PLUGIN_PATH} ${BUILD_PATH})
endmacro(add_subdirectory)

# ============================================================
# Wrapper pour add_assist_plugin
# ============================================================
macro(add_assist_plugin)
    add_subdirectory(${ARGN})
endmacro()

macro(add_sofa)
    add_subdirectory(${ARGN})
endmacro()

macro(add_sofa_plugin)
    add_subdirectory(${ARGN})
endmacro()

macro(add_ros2_plugin)
    add_subdirectory(${ARGN})
endmacro()


# ============================================================
# Tri topologique des targets
# ============================================================
function(sort_targets_by_dependencies input_list output_list)
    set(sorted "")
    set(pending ${input_list})
    set(done "")
    while(pending)
        set(progress FALSE)
        foreach(t ${pending})
            set(deps "${${t}_DEPENDENCIES}")
            list(FILTER deps EXCLUDE REGEX "^$")  # enlever les chaînes vides
            set(all_done TRUE)
            foreach(d IN LISTS deps)
                list(FIND done ${d} idx)
                if(idx EQUAL -1)
                    set(all_done FALSE)
                    break()
                endif()
            endforeach()
            if(all_done)
                list(APPEND sorted ${t})
                list(APPEND done ${t})
                list(REMOVE_ITEM pending ${t})
                set(progress TRUE)
            endif()
        endforeach()
        if(NOT progress)
            # Les dépendances restantes ne peuvent pas être satisfaites (cycle ou manquantes)
            list(APPEND sorted ${pending})
            break()
        endif()
    endwhile()
    set(${output_list} "${sorted}" PARENT_SCOPE)
endfunction()
# ============================================================
# Écriture silencieuse des fichiers CMake et log
# ============================================================
function(write_assist_targets)
    # Trier les targets selon leurs dépendances
    sort_targets_by_dependencies("${ASSIST_TARGETS}" sorted_targets)

    # Créer le répertoire pour les fichiers si nécessaire
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}")

    set(output_cmake "${CMAKE_BINARY_DIR}/assist_targets.cmake")
    set(output_log "${CMAKE_BINARY_DIR}/assist_targets.log")

    file(WRITE "${output_cmake}" "# Generated by assist_prebuild_simple_generic.cmake\n\n")
    file(WRITE "${output_log}" "ASSIST TARGETS REPORT\n====================\n\n")

    set(buildable "")
    set(non_buildable "")
    set(non_buildable_deps "")
    set(added_sources "")  # Pour éviter les doublons de répertoire

    foreach(t ${sorted_targets})
        set(deps "${${t}_DEPENDENCIES}")
        list(FILTER deps EXCLUDE REGEX "^$")
        set(all_deps_found TRUE)
        set(missing_deps "")

        foreach(d IN LISTS deps)
            # Vérifier si la target existe déjà
            list(FIND sorted_targets ${d} idx)
            if(idx EQUAL -1)
                # Essayer un find_package silencieux
                find_package(${d} QUIET)
                if(NOT DEFINED ${d}_FOUND OR NOT ${d}_FOUND)
                    list(APPEND missing_deps ${d})
                    set(all_deps_found FALSE)
                endif()
            endif()
        endforeach()

        if(all_deps_found)
            list(APPEND buildable ${t})
            # Écriture unique du add_subdirectory par répertoire source
            list(FIND added_sources "${${t}_SOURCE}" idx)
            if(idx EQUAL -1)
                file(APPEND "${output_cmake}" "add_subdirectory(${${t}_SOURCE} ${ASSIST_BINARY_DIR}/${t})\n")
                list(APPEND added_sources "${${t}_SOURCE}")
            endif()
        else()
            list(APPEND non_buildable ${t})

            if(missing_deps)
                string(REPLACE ";" ", " deps_str "${missing_deps}")
            else()
                set(deps_str "(none)")
            endif()
            list(APPEND non_buildable_deps "${deps_str}")
        endif()
    endforeach()

    # Log uniquement pour les targets non-buildables
    if(non_buildable)
        file(APPEND "${output_log}" "Non-buildable targets:\n")
        list(LENGTH non_buildable n)
        foreach(idx RANGE 0 ${n}-1)
            list(GET non_buildable ${idx} t)
            list(GET non_buildable_deps ${idx} dep_str)
            file(APPEND "${output_log}" "  ${t} -> missing dependencies: ${dep_str}\n")
        endforeach()
    endif()
endfunction()
