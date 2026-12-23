# ============================================================
#  Assist build orchestration entry point
#
# ============================================================

set(ASSIST_BUILD_PATH "${CMAKE_BINARY_DIR}/build")

option(ASSIST_STRICT_WARNINGS
    "Enable the common warning set on Assist-owned targets"
    ON)
option(ASSIST_EXTERNAL_WARNINGS
    "Show compiler warnings emitted while building external modules"
    OFF)

if(WIN32)
    # Keep the object paths from a legacy incremental build stable.
    set(_assist_compact_default ON)
    if(IS_DIRECTORY "${ASSIST_BUILD_PATH}/assist/lib/assist_core")
        set(_assist_compact_default OFF)
    endif()
    option(ASSIST_COMPACT_WINDOWS_BUILD "Use short Windows build directories" "${_assist_compact_default}")
    if(ASSIST_COMPACT_WINDOWS_BUILD AND NOT DEFINED CMAKE_OBJECT_PATH_MAX)
        set(CMAKE_OBJECT_PATH_MAX 240)
    endif()
endif()

set(ASSIST_INSTALL_PREFIX ${CMAKE_BINARY_DIR}/install)
set(ASSIST_INSTALL_BIN "${ASSIST_INSTALL_PREFIX}/bin")
if(APPLE)
    set(ASSIST_INSTALL_LIBS "${ASSIST_INSTALL_PREFIX}/lib")
    set(ASSIST_INSTALL_PLUGINS "${ASSIST_INSTALL_LIBS}/plugins")
else()
    set(ASSIST_INSTALL_LIBS "${ASSIST_INSTALL_BIN}/lib")
    set(ASSIST_INSTALL_PLUGINS "${ASSIST_INSTALL_BIN}/plugins")
endif()
set(ASSIST_RUNTIME_OUTPUT_DIRECTORY "${ASSIST_INSTALL_BIN}")

set(CMAKE_INSTALL_PREFIX ${ASSIST_INSTALL_PREFIX})
set(CMAKE_INSTALL_LIBS ${ASSIST_INSTALL_LIBS})
set(CMAKE_INSTALL_BIN ${ASSIST_INSTALL_BIN})
set(ASSIST_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${ASSIST_ARCHIVE_OUTPUT_DIRECTORY}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ASSIST_RUNTIME_OUTPUT_DIRECTORY})
# Windows DLLs need an import archive for dependent Assist targets. Most
# bundled vendors do not annotate exports with __declspec(dllexport).
# Keep this policy in the Assist orchestration layer, before any add_library.
option(ASSIST_WINDOWS_EXPORT_ALL_SYMBOLS
    "Automatically export symbols from Assist DLLs on Windows"
    ON)
if(WIN32 AND ASSIST_WINDOWS_EXPORT_ALL_SYMBOLS)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()


file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/lib/disable_targets)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/lib/assist)
file(MAKE_DIRECTORY ${ASSIST_INSTALL_PLUGINS})

set(CMAKE_SKIP_BUILD_RPATH FALSE)
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)

# Runtime library paths are global to the Assist installation layout:
# Executables and their runtime directories are staged under install/bin.
# Never send Unix RPATH flags to a Windows linker.
if(APPLE)
    set(_ASSIST_LIBRARY_ORIGIN "@loader_path")
elseif(UNIX)
    set(_ASSIST_LIBRARY_ORIGIN "\$ORIGIN")
else()
    set(_ASSIST_LIBRARY_ORIGIN "")
endif()
if(_ASSIST_LIBRARY_ORIGIN)
    set(CMAKE_INSTALL_RPATH
        "${_ASSIST_LIBRARY_ORIGIN};${_ASSIST_LIBRARY_ORIGIN}/lib;${_ASSIST_LIBRARY_ORIGIN}/plugins;${_ASSIST_LIBRARY_ORIGIN}/../lib;${_ASSIST_LIBRARY_ORIGIN}/../plugins")
    set(CMAKE_BUILD_RPATH
        "${_ASSIST_LIBRARY_ORIGIN};${_ASSIST_LIBRARY_ORIGIN}/lib;${_ASSIST_LIBRARY_ORIGIN}/plugins;${_ASSIST_LIBRARY_ORIGIN}/../lib;${_ASSIST_LIBRARY_ORIGIN}/../plugins")
else()
    set(CMAKE_INSTALL_RPATH "")
    set(CMAKE_BUILD_RPATH "")
endif()
unset(_ASSIST_LIBRARY_ORIGIN)

set(CMAKE_INSTALL_RPATH_USE_LINK_PATH FALSE)

# Keep one output policy for every platform. CMake classifies a Windows DLL as
# a RUNTIME artifact and a Unix shared object as a LIBRARY artifact, so the
# same function naturally produces a usable layout without wrapper launchers:
#   bin[/<config>]       executables and ordinary Windows DLLs
#   bin/lib[/<config>]   ordinary Unix shared libraries
#   bin/plugins[/<config>] runtime plugins on every platform
#   lib[/<config>]       static libraries and Windows import libraries
function(assist_set_target_output_directories TARGET_NAME)
    set(options PLUGIN)
    cmake_parse_arguments(ASSIST_OUTPUT "${options}" "" "" ${ARGN})

    set(_assist_library_directory "${ASSIST_INSTALL_LIBS}")
    set(_assist_runtime_directory "${ASSIST_INSTALL_BIN}")
    if(ASSIST_OUTPUT_PLUGIN)
        set(_assist_library_directory "${ASSIST_INSTALL_PLUGINS}")
        if(WIN32)
            set(_assist_runtime_directory "${ASSIST_INSTALL_PLUGINS}")
        endif()
    endif()

    set_target_properties(${TARGET_NAME} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY "${ASSIST_ARCHIVE_OUTPUT_DIRECTORY}"
        LIBRARY_OUTPUT_DIRECTORY "${_assist_library_directory}"
        RUNTIME_OUTPUT_DIRECTORY "${_assist_runtime_directory}")
    if(MSVC)
        set_target_properties(${TARGET_NAME} PROPERTIES
            PDB_OUTPUT_DIRECTORY "${ASSIST_ARCHIVE_OUTPUT_DIRECTORY}")
    endif()
endfunction()

#list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/lib/assist")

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
    if(WIN32 AND ASSIST_COMPACT_WINDOWS_BUILD)
        # The same module name can occur in multiple source directories.
        # Hash its source-relative path for a short, stable, unique location.
        string(SHA256 _assist_module_hash "${RELATIVE_PATH}")
        string(SUBSTRING "${_assist_module_hash}" 0 12 _assist_module_id)
        set("${ARGV1}" "${CMAKE_BINARY_DIR}/o/${_assist_module_id}" PARENT_SCOPE)
    else()
        set("${ARGV1}" "${ASSIST_BUILD_PATH}/${RELATIVE_PATH}" PARENT_SCOPE)
    endif()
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
    # Si la dépendance commence par '-', alors elle va directement dans LINK_NOW_VAR
    if(DEP MATCHES "^-")
        list(APPEND ${LINK_NOW_VAR} "${DEP}")
        set(${LINK_NOW_VAR} "${${LINK_NOW_VAR}}" PARENT_SCOPE)
        return()
    endif()

    # 1) Cas 1 : la target existe sous ce nom
    if(TARGET "${DEP}")
        get_property(IS_IMPORTED TARGET "${DEP}" PROPERTY IMPORTED)
        if(IS_IMPORTED)
            assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES ${DEP})
            # message("    [SYSTEM ${DEP}] ==> TARGET")
            list(APPEND ${LINK_NOW_VAR} "${DEP}")
            set(${LINK_NOW_VAR} "${${LINK_NOW_VAR}}" PARENT_SCOPE)
        else()
            get_target_property(ALIASED "${DEP}" ALIASED_TARGET)
            if(ALIASED)
                assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES ${DEP})
                # message("    [ALIAS ${DEP}] ==> TARGET")
                list(APPEND ${LINK_NOW_VAR} "${DEP}")
                set(${LINK_NOW_VAR} "${${LINK_NOW_VAR}}" PARENT_SCOPE)
            else()
                assist_append_global_property(ASSIST_BUILDING_DEPENDENCIES ${DEP})
                # message("    [INTERN ${DEP}] ==> TARGET")
                list(APPEND ${INTERNAL_LINK_VAR} "${DEP}")
                set(${INTERNAL_LINK_VAR} "${${INTERNAL_LINK_VAR}}" PARENT_SCOPE)
            endif()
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


# --- wrapper target_sources ---
# Keep Assist's historical normalization for ordinary source lists, but pass
# through modern CMake source declarations unchanged.  Imported packages such
# as VTK 9.5 use target_sources(... FILE_SET ... TYPE HEADERS ...), and those
# keywords are syntax, not file paths.
macro(target_sources)
    set(PARAMS ${ARGN})
    list(REMOVE_AT PARAMS 0)

    set(_assist_target_sources_imported FALSE)
    if(TARGET "${ARGV0}")
        get_property(_assist_target_sources_imported TARGET "${ARGV0}" PROPERTY IMPORTED)
    endif()

    list(FIND PARAMS "FILE_SET" _assist_file_set_index)
    if(_assist_target_sources_imported OR NOT _assist_file_set_index EQUAL -1)
        _target_sources(${ARGN})
    else()
        set(ABSOLUTE_SOURCES "")

        foreach(SOURCE_PARAM IN LISTS PARAMS)
            if("${SOURCE_PARAM}" STREQUAL "PRIVATE" OR
               "${SOURCE_PARAM}" STREQUAL "PUBLIC" OR
               "${SOURCE_PARAM}" STREQUAL "INTERFACE")
                list(APPEND ABSOLUTE_SOURCES "${SOURCE_PARAM}")
            elseif("${SOURCE_PARAM}" MATCHES "^\\$<")
                # Generator expressions are valid target_sources() arguments.
                list(APPEND ABSOLUTE_SOURCES "${SOURCE_PARAM}")
            elseif(EXISTS "${SOURCE_PARAM}")
                list(APPEND ABSOLUTE_SOURCES "${SOURCE_PARAM}")
            elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${SOURCE_PARAM}")
                list(APPEND ABSOLUTE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/${SOURCE_PARAM}")
            else()
                message(WARNING "Error : Cannot find source file ${SOURCE_PARAM} in ${ARGV0}")
            endif()
        endforeach()
        _target_sources(${ARGV0} ${ABSOLUTE_SOURCES})
    endif()
endmacro()

macro(add_library)
    if("${ARGN}" MATCHES "IMPORTED|ALIAS")
        _add_library(${ARGN})
        assist_append_global_property(ASSIST_IMPORTED_DEPENDENCIES "${ARGV0}")
    else()
        print_info("FOUND" ${ARGV0} ${CMAKE_CURRENT_SOURCE_DIR})
        assist_set_global_property(ASSIST_CURRENT_TARGET ${ARGV0})

        _add_library(${ARGN})
        assist_get_global_property(ASSIST_EXTERNAL_TARGET_CONTEXT)
        if(ASSIST_EXTERNAL_TARGET_CONTEXT)
            set_property(TARGET ${ARGV0} PROPERTY ASSIST_EXTERNAL_TARGET TRUE)
        endif()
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
        assist_set_global_property(ASSIST_CURRENT_TARGET ${ARGV0})

        _add_executable(${ARGN})
        assist_get_global_property(ASSIST_EXTERNAL_TARGET_CONTEXT)
        if(ASSIST_EXTERNAL_TARGET_CONTEXT)
            set_property(TARGET ${ARGV0} PROPERTY ASSIST_EXTERNAL_TARGET TRUE)
        endif()
        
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
        # Every package lookup performed through this wrapper is optional at
        # configure time: the dependency resolver disables targets whose
        # packages remain unavailable.  Explicitly make lookups without a
        # REQUIRED/QUIET keyword quiet too, otherwise CMake prints a warning
        # for optional packages such as SofaGLFW's FFMPEG_exec helper.
        list(FIND args "QUIET" _assist_find_package_quiet_index)
        if(_assist_find_package_quiet_index EQUAL -1)
            list(APPEND args QUIET)
        endif()

        if(POLICY CMP0167)
            cmake_policy(PUSH)
            cmake_policy(SET CMP0167 OLD)
        endif()

        _find_package(${args})

        if(POLICY CMP0167)
            cmake_policy(POP)
        endif()
    endif()

    # if(NOT ${ARGV0}_FOUND)
    #     assist_append_global_property(ASSIST_MISSING_FIND_PACKAGE "${ARGV0}")
    # endif()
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
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(_assist_parent_callback "${ASSIST_ACTIVATION_CALLBACK}")
    if(_assist_parent_callback STREQUAL "assist_target_callback" OR
       _assist_parent_callback STREQUAL "sofa_plugin_callback")
        assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "")
    endif()
    assist_set_global_property(ASSIST_FIND_PACKAGE "")
    if(WIN32 AND ASSIST_COMPACT_WINDOWS_BUILD
       AND CMAKE_CURRENT_SOURCE_DIR MATCHES "/sofa/Sofa(/|$)"
       AND ("${ARGC}" EQUAL 1 OR ("${ARGC}" EQUAL 2 AND "${ARGV1}" STREQUAL "")))
        # SOFA component directories are deeply nested. Keep explicit
        # binary directories and add_subdirectory options from vendors.
        get_filename_component(_assist_sofa_source "${ARGV0}" ABSOLUTE)
        get_build_path("${_assist_sofa_source}" _assist_sofa_binary)
        _add_subdirectory("${_assist_sofa_source}" "${_assist_sofa_binary}")
    else()
        _add_subdirectory(${ARGN})
    endif()
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${_assist_parent_callback}")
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
            # An explicitly requested plugin inherits its callback. Plain
            # add_subdirectory calls inside it do not (see the wrapper above).
            assist_set_global_property(ASSIST_FIND_PACKAGE "")
            _add_subdirectory(${PLUGIN_PATH} ${BUILD_PATH})
        endif()
    endif()
    assist_set_global_property(ASSIST_FIND_PACKAGE "")
endmacro()

function(add_assist_plugin)
    assist_get_global_property(ASSIST_ACTIVATION_CALLBACK)
    set(OLD_CALLBACK "${ASSIST_ACTIVATION_CALLBACK}")
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "assist_target_callback")
    assist_add_subdirectory(${ARGN})
    assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "${OLD_CALLBACK}")
endfunction()

# SOFA assigns IDE FOLDER properties such as "libraries", "applications" and
# "Sofa.Component". In an embedded build Qt Creator otherwise shows these at
# the project root. This command is defined in the top-level CMake scope so it
# can be deferred until every SOFA and SofaPython3 target has been activated.
function(assist_group_embedded_sofa_ide_targets)
    get_property(_assist_sofa_targets GLOBAL PROPERTY ASSIST_BUILD_TARGET)
    get_property(_assist_sofa_root GLOBAL PROPERTY ASSIST_EMBEDDED_SOFA_ROOT)
    if(NOT _assist_sofa_root)
        set(_assist_sofa_root
            "${CMAKE_SOURCE_DIR}/assist/extlibs/sofa/sofa")
    endif()
    if(NOT EXISTS "${_assist_sofa_root}")
        return()
    endif()

    file(REAL_PATH "${_assist_sofa_root}" _assist_sofa_root_real)
    set(_assist_sofapython_root
        "${CMAKE_SOURCE_DIR}/assist/extlibs/sofapython3/SofaPython3")
    if(EXISTS "${_assist_sofapython_root}")
        file(REAL_PATH "${_assist_sofapython_root}" _assist_sofapython_root_real)
    endif()

    set(_assist_grouped 0)
    foreach(_assist_target IN LISTS _assist_sofa_targets)
        if(NOT TARGET "${_assist_target}")
            continue()
        endif()
        get_target_property(_assist_folder "${_assist_target}" FOLDER)
        if(NOT _assist_folder OR
           _assist_folder MATCHES "^assist/extlibs/sofa(/|$)")
            continue()
        endif()
        get_target_property(_assist_source "${_assist_target}" SOURCE_DIR)
        if(NOT _assist_source OR NOT EXISTS "${_assist_source}")
            continue()
        endif()
        file(REAL_PATH "${_assist_source}" _assist_source_real)

        set(_assist_vendor_target FALSE)
        foreach(_assist_vendor_root IN ITEMS
                "${_assist_sofa_root_real}" "${_assist_sofapython_root_real}")
            if(_assist_vendor_root)
                string(FIND "${_assist_source_real}/" "${_assist_vendor_root}/"
                    _assist_prefix_position)
                if(_assist_prefix_position EQUAL 0)
                    set(_assist_vendor_target TRUE)
                    break()
                endif()
            endif()
        endforeach()
        if(_assist_vendor_target)
            set_property(TARGET "${_assist_target}" PROPERTY FOLDER
                "assist/extlibs/sofa/${_assist_folder}")
            math(EXPR _assist_grouped "${_assist_grouped} + 1")
        endif()
    endforeach()
    message(STATUS
        "ASSIST: grouped ${_assist_grouped} embedded SOFA IDE targets under assist/extlibs/sofa/")
endfunction()

# Activate a version-pinned external library wrapper on demand.
#
# Each wrapper is a first-level submodule at ``assist/extlibs/<name>`` (with
# underscores in the logical CMake name represented by hyphens in the path).
# Its own submodules point to the
# upstream source repositories.  Consumers only name the logical exlib here;
# they never need to know where its sources live or add them a second time.
# The wrapper must define the matching sentinel target
# ``assist_exlib_<name>``.  CMake targets are global, so this also makes the
# operation idempotent when several Assist plugins use the same dependency.
function(add_assist_exlib EXLIB_NAME)
    if(NOT EXLIB_NAME MATCHES "^[A-Za-z0-9_]+$")
        message(FATAL_ERROR
            "Invalid Assist exlib name '${EXLIB_NAME}'. Use letters, digits and underscores.")
    endif()

    string(TOLOWER "${EXLIB_NAME}" _assist_exlib_name)
    string(REPLACE "_" "-" _assist_exlib_directory "${_assist_exlib_name}")
    set(_assist_exlib_target "assist_exlib_${_assist_exlib_name}")
    if(TARGET "${_assist_exlib_target}")
        return()
    endif()

    # get_plugin_path predates output-variable arguments and writes
    # PLUGIN_PATH in its caller's scope.
    get_plugin_path("extlibs/${_assist_exlib_directory}" PLUGIN_PATH)
    set(_assist_exlib_path "${PLUGIN_PATH}")
    if(NOT _assist_exlib_path OR NOT EXISTS "${_assist_exlib_path}/CMakeLists.txt")
        message(FATAL_ERROR
            "Assist exlib '${_assist_exlib_name}' is required but unavailable. "
            "Initialize assist/extlibs/${_assist_exlib_directory} "
            "(git submodule update --init --recursive).")
    endif()

    get_build_path("${_assist_exlib_path}" _assist_exlib_build_path)
    # Use the normal wrapper so external CMake projects do not inherit a
    # plugin activation callback from their consumer.
    # Deprecation/developer warnings in pinned upstream CMake files are not
    # actionable from the ASSIST super-project.  Keep them local and quiet;
    # ordinary errors and explicit message(WARNING) diagnostics still pass.
    set(_assist_had_warn_deprecated FALSE)
    if(DEFINED CMAKE_WARN_DEPRECATED)
        set(_assist_had_warn_deprecated TRUE)
        set(_assist_saved_warn_deprecated "${CMAKE_WARN_DEPRECATED}")
    endif()
    set(_assist_had_suppress_developer_warnings FALSE)
    if(DEFINED CMAKE_SUPPRESS_DEVELOPER_WARNINGS)
        set(_assist_had_suppress_developer_warnings TRUE)
        set(_assist_saved_suppress_developer_warnings
            "${CMAKE_SUPPRESS_DEVELOPER_WARNINGS}")
    endif()
    set(CMAKE_WARN_DEPRECATED OFF)
    set(CMAKE_SUPPRESS_DEVELOPER_WARNINGS ON)
    add_subdirectory("${_assist_exlib_path}" "${_assist_exlib_build_path}")
    if(_assist_had_warn_deprecated)
        set(CMAKE_WARN_DEPRECATED "${_assist_saved_warn_deprecated}")
    else()
        unset(CMAKE_WARN_DEPRECATED)
    endif()
    if(_assist_had_suppress_developer_warnings)
        set(CMAKE_SUPPRESS_DEVELOPER_WARNINGS
            "${_assist_saved_suppress_developer_warnings}")
    else()
        unset(CMAKE_SUPPRESS_DEVELOPER_WARNINGS)
    endif()

    if(NOT TARGET "${_assist_exlib_target}")
        message(FATAL_ERROR
            "Assist exlib '${_assist_exlib_name}' did not define required target "
            "${_assist_exlib_target}.")
    endif()

    # Remember the concrete targets introduced by this wrapper.  They are
    # filtered after Assist has resolved its dependency graph, so the explicit
    # exlib build targets compile only external libraries that are actually in
    # use (not every optional target offered by an upstream project).
    assist_collect_directory_targets(
        "${_assist_exlib_path}" _assist_exlib_created_targets)
    set_property(GLOBAL APPEND PROPERTY
        "ASSIST_EXLIB_TARGETS_${_assist_exlib_name}"
        ${_assist_exlib_created_targets})
    set_property(GLOBAL APPEND PROPERTY
        ASSIST_EXLIB_NAMES "${_assist_exlib_name}")
endfunction()

macro(assist_create_plugin TARGET_NAME)
    assist_append_global_property(ASSIST_PLUGINS "${TARGET_NAME}")
endmacro()

# Autoload behavior is plugin manifest metadata. The compatibility command,
# when needed by an older out-of-tree plugin, is provided by plugin_metadata.cmake.

macro(write_config_in_file)
    get_target_property(_PROJECT_INCLUDE ${ARGV0} INCLUDE_DIRECTORIES)
    get_target_property(_PROJECT_SOURCE_DIR ${ARGV0} SOURCE_DIR)
    assist_get_target_property(${ARGV0} FIND_PACKAGE)
    assist_get_target_property(${ARGV0} INTERNAL_LINK)

    set(CONFIG_FILE ${CMAKE_BINARY_DIR}/lib/assist/${ARGV0}Config.cmake)

file(WRITE ${CONFIG_FILE}
"# ========================================
# Auto-generated by assist_prebuild.cmake
# Do not edit manually
# ========================================

#This file is automatically generated do not modify it
# CMake package configuration file for the plugin
")

# Preserve project-provided Find modules in the generated build-tree package.
# Sofa.Config, for example, supplies FindSTB.cmake and FindDiffLib.cmake here.
if(IS_DIRECTORY "${_PROJECT_SOURCE_DIR}/cmake/Modules")
    file(APPEND ${CONFIG_FILE}
        "list(APPEND CMAKE_MODULE_PATH \"${_PROJECT_SOURCE_DIR}/cmake/Modules\")\n")
endif()

# Forward build-tree package hints needed by project-provided Find modules.
# Header-only dependencies such as SOFA's STB and DiffLib are not link targets,
# so their source locations cannot be recovered from the exported Targets file.
foreach(package IN LISTS FIND_PACKAGE)
    string(REGEX MATCH "^[^ ]+" _assist_package_name "${package}")
    string(TOLOWER "${_assist_package_name}" _assist_package_name_lower)
    string(TOUPPER "${_assist_package_name}" _assist_package_name_upper)
    foreach(_assist_package_prefix IN ITEMS
            "${_assist_package_name}"
            "${_assist_package_name_lower}"
            "${_assist_package_name_upper}")
        foreach(_assist_hint_suffix IN ITEMS ROOT DIR INCLUDE_DIR INCLUDE_DIRS)
            set(_assist_hint_variable
                "${_assist_package_prefix}_${_assist_hint_suffix}")
            if(DEFINED ${_assist_hint_variable} AND
               NOT "${${_assist_hint_variable}}" STREQUAL "")
                file(APPEND ${CONFIG_FILE}
                    "set(${_assist_hint_variable} [==[${${_assist_hint_variable}}]==])\n")
            endif()
        endforeach()
    endforeach()
endforeach()

# The Assist dependency resolver delays links between in-tree targets until
# activation.  Consequently, helpers such as sofa_find_package() often see an
# already existing target and do not call the wrapped find_package(), so those
# dependencies are absent from FIND_PACKAGE above.  Exported target files still
# reference them, though, and standalone consumers (notably colcon packages)
# then fail with a missing imported target.
#
# Recreate the direct in-tree dependency edges in each generated package
# config.  Their own configs do the same recursively; the TARGET guard also
# makes dependency cycles harmless.
foreach(package IN LISTS INTERNAL_LINK)
    if(TARGET "${package}")
        get_target_property(_assist_package_imported "${package}" IMPORTED)
        get_target_property(_assist_package_aliased "${package}" ALIASED_TARGET)
        if(NOT _assist_package_imported AND NOT _assist_package_aliased)
            file(APPEND ${CONFIG_FILE}
                "if(NOT TARGET ${package})\n"
                "    find_package(${package} REQUIRED)\n"
                "endif()\n")
        endif()
    endif()
endforeach()

# Load external dependencies after the internal package chain.  An internal
# config may extend CMAKE_MODULE_PATH for dependencies found by this package.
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

macro(export)
#    NO EXPORT ALLOWED
endmacro()

macro(install)
#    NO INSTALL ALLOWED
#    assist_get_global_property(ASSIST_CURRENT_TARGET)

endmacro()

macro(assist_make_export_install TARGET_NAME)
#    _install(TARGETS ${ASSIST_CURRENT_TARGET}
#         EXPORT AssistTargets
#         LIBRARY DESTINATION ${ASSIST_INSTALL_LIBS}
#         PUBLIC_HEADER DESTINATION include)
    _export(TARGETS ${TARGET_NAME} FILE "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Targets.cmake")
endmacro()

macro(assist_generate_plugin TARGET_NAME)
    set(SYMLINK_FILE "${ASSIST_INSTALL_PLUGINS}/${TARGET_NAME}")
    # Fallback for projects that include assist.cmake without the richer
    # plugin_metadata.cmake extension.  Create the marker while configuring;
    # the compatibility target remains available when explicitly requested,
    # but performs no unconditional work during an incremental build.
    file(TOUCH "${SYMLINK_FILE}")
    if(NOT TARGET ${TARGET_NAME}_LINK_PLUGIN)
        add_custom_target(${TARGET_NAME}_LINK_PLUGIN)
        add_dependencies(${TARGET_NAME}_LINK_PLUGIN ${TARGET_NAME})
    endif()
endmacro()

function(assist_apply_compile_options TARGET_NAME)
    if(NOT TARGET ${TARGET_NAME})
        return()
    endif()

    get_target_property(_imported ${TARGET_NAME} IMPORTED)
    if(_imported)
        return()
    endif()

    get_target_property(_target_type ${TARGET_NAME} TYPE)
    if(_target_type STREQUAL "INTERFACE_LIBRARY")
        return()
    endif()

    # Apply platform-specific options to every *activated* Assist target.
    # Disabled targets still retain their actual missing-dependency reasons.
    if(WIN32)
        target_compile_definitions(${TARGET_NAME} PRIVATE
            NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    if(MSVC)
        # Legacy math constants such as M_PI are guarded by the MSVC CRT.
        # Use the same definition for every Assist-managed target.
        target_compile_definitions(${TARGET_NAME} PRIVATE _USE_MATH_DEFINES)
        # Avoid MSVC C1128 on heavily-instantiated C++ translation units.
        target_compile_options(${TARGET_NAME} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:/bigobj>)
    endif()

    # Keep strict warnings on Assist sources, but do not impose them on vendored
    # targets.  Integrations can mark a third-party target from their parent
    # CMakeLists.txt with assist_mark_target_external() without editing the
    # vendored source tree.
    get_target_property(_assist_external_target ${TARGET_NAME} ASSIST_EXTERNAL_TARGET)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        if(_assist_external_target)
            if(NOT ASSIST_EXTERNAL_WARNINGS)
                target_compile_options(${TARGET_NAME} PRIVATE
                    $<$<COMPILE_LANGUAGE:C,CXX>:-w>)
            endif()
        elseif(ASSIST_STRICT_WARNINGS)
            target_compile_options(${TARGET_NAME} PRIVATE
                $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>)
        endif()
    endif()

    # Common Linux linker policy
    if(UNIX AND NOT APPLE)
        target_link_options(${TARGET_NAME} PRIVATE
            -Wl,--no-as-needed
        )
    endif()

endfunction()

function(assist_mark_target_external)
    foreach(_target IN LISTS ARGN)
        if(TARGET ${_target})
            set_property(TARGET ${_target} PROPERTY ASSIST_EXTERNAL_TARGET TRUE)

            # Headers exported by a vendored target must not leak third-party
            # diagnostics into Assist translation units.  Keep the regular
            # interface includes for consumers and classify the same paths as
            # system includes from the integration layer.
            get_target_property(_interface_includes ${_target} INTERFACE_INCLUDE_DIRECTORIES)
            if(_interface_includes)
                set_property(TARGET ${_target} APPEND PROPERTY
                    INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${_interface_includes}")
            endif()
        endif()
    endforeach()
endfunction()

function(assist_mark_directory_targets_external DIRECTORY_PATH)
    if(NOT IS_DIRECTORY "${DIRECTORY_PATH}")
        return()
    endif()

    get_property(_directory_targets
        DIRECTORY "${DIRECTORY_PATH}" PROPERTY BUILDSYSTEM_TARGETS)
    if(_directory_targets)
        assist_mark_target_external(${_directory_targets})
    endif()

    get_property(_subdirectories
        DIRECTORY "${DIRECTORY_PATH}" PROPERTY SUBDIRECTORIES)
    foreach(_subdirectory IN LISTS _subdirectories)
        assist_mark_directory_targets_external("${_subdirectory}")
    endforeach()
endfunction()

# Apply the external-warning policy after the complete CMake tree has been
# configured.  Some bundled projects (notably SOFA) create their targets with
# plain add_library() calls, so they never pass through assist_configure_target
# and cannot be silenced reliably at target-creation time.
function(assist_finalize_exlib_warning_policy)
    if(ASSIST_EXTERNAL_WARNINGS)
        return()
    endif()

    set(_assist_exlibs_root "${CMAKE_SOURCE_DIR}/assist/extlibs")
    if(NOT IS_DIRECTORY "${_assist_exlibs_root}")
        return()
    endif()
    file(REAL_PATH "${_assist_exlibs_root}" _assist_exlibs_root_real)

    assist_collect_directory_targets(
        "${CMAKE_SOURCE_DIR}" _assist_all_cmake_targets)
    set(_assist_silenced_target_count 0)
    foreach(_assist_target IN LISTS _assist_all_cmake_targets)
        if(NOT TARGET "${_assist_target}")
            continue()
        endif()

        get_target_property(_assist_imported "${_assist_target}" IMPORTED)
        get_target_property(_assist_aliased "${_assist_target}" ALIASED_TARGET)
        get_target_property(_assist_type "${_assist_target}" TYPE)
        get_target_property(_assist_source_dir "${_assist_target}" SOURCE_DIR)
        if(_assist_imported OR _assist_aliased OR
           NOT _assist_type MATCHES
               "^(EXECUTABLE|STATIC_LIBRARY|SHARED_LIBRARY|MODULE_LIBRARY|OBJECT_LIBRARY)$" OR
           NOT _assist_source_dir OR NOT EXISTS "${_assist_source_dir}")
            continue()
        endif()

        file(REAL_PATH "${_assist_source_dir}" _assist_source_dir_real)
        string(FIND "${_assist_source_dir_real}/"
            "${_assist_exlibs_root_real}/" _assist_exlib_prefix_position)
        if(NOT _assist_exlib_prefix_position EQUAL 0)
            continue()
        endif()

        assist_mark_target_external("${_assist_target}")
        if(MSVC)
            target_compile_options("${_assist_target}" PRIVATE
                "$<$<COMPILE_LANGUAGE:C,CXX>:/w>"
                "$<$<COMPILE_LANGUAGE:CUDA>:-w>")
        else()
            target_compile_options("${_assist_target}" PRIVATE
                "$<$<COMPILE_LANGUAGE:C,CXX,CUDA>:-w>")
        endif()
        math(EXPR _assist_silenced_target_count
            "${_assist_silenced_target_count} + 1")
    endforeach()

    message(STATUS
        "ASSIST: disabled compiler warnings for ${_assist_silenced_target_count} assist/extlibs targets")
endfunction()

# Return every target created below a source directory.  This is used to expose
# explicit build entry points for external libraries without changing how their
# normal dependency edges work.
function(assist_collect_directory_targets DIRECTORY_PATH OUTPUT_VARIABLE)
    if(NOT IS_DIRECTORY "${DIRECTORY_PATH}")
        set(${OUTPUT_VARIABLE} "" PARENT_SCOPE)
        return()
    endif()

    get_property(_assist_collected_targets
        DIRECTORY "${DIRECTORY_PATH}" PROPERTY BUILDSYSTEM_TARGETS)
    get_property(_assist_subdirectories
        DIRECTORY "${DIRECTORY_PATH}" PROPERTY SUBDIRECTORIES)
    foreach(_assist_subdirectory IN LISTS _assist_subdirectories)
        assist_collect_directory_targets(
            "${_assist_subdirectory}" _assist_subdirectory_targets)
        list(APPEND _assist_collected_targets ${_assist_subdirectory_targets})
    endforeach()

    list(REMOVE_DUPLICATES _assist_collected_targets)
    set(${OUTPUT_VARIABLE} "${_assist_collected_targets}" PARENT_SCOPE)
endfunction()

function(assist_register_target_options_callback CALLBACK)
    get_property(_callbacks GLOBAL PROPERTY ASSIST_TARGET_OPTIONS_CALLBACKS)

    if(NOT _callbacks)
        set(_callbacks "")
    endif()

    list(APPEND _callbacks ${CALLBACK})
    list(REMOVE_DUPLICATES _callbacks)

    set_property(GLOBAL PROPERTY ASSIST_TARGET_OPTIONS_CALLBACKS "${_callbacks}")
endfunction()


function(assist_apply_registered_target_options TARGET_NAME)
    get_property(_callbacks GLOBAL PROPERTY ASSIST_TARGET_OPTIONS_CALLBACKS)

    #call registered callback for config (gpu/sofa/ros)
    foreach(_callback IN LISTS _callbacks)
        cmake_language(CALL ${_callback} ${TARGET_NAME})
    endforeach()
endfunction()

function(assist_configure_target TARGET_NAME)
    assist_apply_compile_options(${TARGET_NAME})
    assist_apply_registered_target_options(${TARGET_NAME})
endfunction()

macro(assist_target_callback TARGET_NAME)
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)

    assist_configure_target(${TARGET_NAME})
    assist_target_link_library(${TARGET_NAME})

    assist_find_global_property(ASSIST_PLUGINS "${TARGET_NAME}" IDX_PLUGIN)
    if (NOT IDX_PLUGIN EQUAL -1)
        assist_generate_plugin(${TARGET_NAME})
    endif()

    write_config_in_file(${TARGET_NAME})
    assist_make_export_install(${TARGET_NAME})

    if(NOT IDX_PLUGIN EQUAL -1 AND NOT "${TARGET_NAME}" STREQUAL "assist_core")
        assist_set_target_output_directories(${TARGET_NAME} PLUGIN)
    else()
        assist_set_target_output_directories(${TARGET_NAME})
    endif()
endmacro()

# Libraries introduced by an ordinary add_subdirectory are build dependencies,
# not plugins. They still need normal linking and output-directory setup.
macro(assist_activate_default TARGET_NAME)
    assist_target_callback(${TARGET_NAME})
endmacro()

# ------------------------------------------------------------
# Fonction : assist_write_internal_dependencies
# ------------------------------------------------------------
function(assist_build_tree)
    message("==============================")
    # cmake_policy(SET CMP0076 NEW)
        
    # _autoload was the pre-manifest registry. Remove stale copies from
    # incremental build trees; current autoload state lives in plugin manifests.
    file(REMOVE "${ASSIST_INSTALL_LIBS}/_autoload")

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

    # Index direct dependents once. The previous activation loop visited every
    # remaining target for every activated target, even when they were unrelated.
    foreach(OTHER_TARGET IN LISTS ACTIVABLE_TARGETS)
        assist_get_target_property(${OTHER_TARGET} MISSING_DEPENDENCIES)
        foreach(DEP IN LISTS MISSING_DEPENDENCIES)
            string(REGEX REPLACE "^.*::" "" DEP_TARGET "${DEP}")
            string(MD5 DEP_KEY "${DEP_TARGET}")
            list(APPEND _assist_dependents_${DEP_KEY} "${OTHER_TARGET}")
        endforeach()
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
            
            # 3) Retirer cette target uniquement des deps qui la mentionnent.
            string(MD5 ACTIVATED_KEY "${TARGET_NAME}")
            foreach(OTHER_TARGET IN LISTS _assist_dependents_${ACTIVATED_KEY})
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

    # Publish the resolved target list for deferred consumers such as
    # assist_cpp_parser. The property name must be the first argument.
    assist_set_global_property(ACTIVATED_TARGETS "${ACTIVATED_TARGETS}")

    ##All the target that were not activated are ignored
    list(APPEND IGNORE_TARGETS "${ACTIVABLE_TARGETS}")
    list(REMOVE_ITEM IGNORE_TARGETS "")

    set(IGNORE_FILES)
    foreach(TARGET_NAME IN LISTS IGNORE_TARGETS)
        if (NOT "${TARGET_NAME}" STREQUAL "")
            assist_get_target_property("${TARGET_NAME}" MISSING_DEPENDENCIES)
            file(WRITE "${CMAKE_BINARY_DIR}/lib/disable_targets/${TARGET_NAME}_Disable.cpp" "//The target ${TARGET_NAME} is disabled due to missing dependencies :\n")
            list(APPEND IGNORE_FILES ${CMAKE_BINARY_DIR}/lib/disable_targets/${TARGET_NAME}_Disable.cpp)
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

    if (NOT "${IGNORE_FILES}" STREQUAL "")
        # Crée une target CUSTOM visible dans Qt Creator
        add_custom_target(Assist_Disable SOURCES ${IGNORE_FILES})
    endif()

            
    # ------------------------------------------------------------
    # Clean libraries/plugins qui ne sont pas activées
    # ------------------------------------------------------------
    file(GLOB_RECURSE ALL_PREV_LIBS
            "${ASSIST_INSTALL_LIBS}/*.so"
            "${ASSIST_INSTALL_LIBS}/*.a"
            "${ASSIST_INSTALL_PLUGINS}/*"
            "${CMAKE_BINARY_DIR}/lib/assist/*Config.cmake"
            "${CMAKE_BINARY_DIR}/lib/assist/*Targets.cmake"
            "${CMAKE_BINARY_DIR}/lib/disable_targets/*.cpp"
            )


    # Récupérer les fichiers activés avec chemin complet
    foreach(TARGET_NAME IN LISTS ACTIVATED_TARGETS)
        if(TARGET ${TARGET_NAME})
            list(REMOVE_ITEM ALL_PREV_LIBS "${ASSIST_INSTALL_LIBS}/lib${TARGET_NAME}.so")
            list(REMOVE_ITEM ALL_PREV_LIBS "${ASSIST_INSTALL_LIBS}/lib${TARGET_NAME}.a")
            assist_get_target_property(${TARGET_NAME} ACTIVATION_CALLBACK)
            assist_find_global_property(ASSIST_PLUGINS "${TARGET_NAME}" IDX_PLUGIN)
            if(ACTIVATION_CALLBACK STREQUAL "sofa_plugin_callback" OR NOT IDX_PLUGIN EQUAL -1)
                list(REMOVE_ITEM ALL_PREV_LIBS "${ASSIST_INSTALL_PLUGINS}/${TARGET_NAME}")
            endif()
            list(REMOVE_ITEM ALL_PREV_LIBS "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Config.cmake")
            list(REMOVE_ITEM ALL_PREV_LIBS "${CMAKE_BINARY_DIR}/lib/assist/${TARGET_NAME}Targets.cmake")
        endif()
    endforeach()

    foreach(TARGET_NAME IN LISTS IGNORE_TARGETS)
        list(REMOVE_ITEM ALL_PREV_LIBS "${CMAKE_BINARY_DIR}/lib/disable_targets/${TARGET_NAME}_Disable.cpp")
    endforeach()

    list(FILTER ALL_PREV_LIBS EXCLUDE REGEX "/plugins/.*\\.(dll|lib|pdb|so)(\\..*)?$")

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
endfunction()

# Create one build target per external wrapper, plus an aggregate target.  This
# runs after assist_build_tree so only targets selected by the resolved Assist
# dependency graph are included.
function(assist_finalize_exlib_build_targets)
    add_custom_target(assist_extlibs
        COMMENT "Build all external libraries used by Assist")

    get_property(_assist_exlib_names GLOBAL PROPERTY ASSIST_EXLIB_NAMES)
    get_property(_assist_activated_targets GLOBAL PROPERTY ACTIVATED_TARGETS)
    list(REMOVE_DUPLICATES _assist_exlib_names)

    foreach(_assist_exlib_name IN LISTS _assist_exlib_names)
        set(_assist_group_target "assist_extlibs_${_assist_exlib_name}")
        add_custom_target(${_assist_group_target}
            COMMENT "Build external library ${_assist_exlib_name}")

        get_property(_assist_candidates GLOBAL PROPERTY
            "ASSIST_EXLIB_TARGETS_${_assist_exlib_name}")
        list(REMOVE_DUPLICATES _assist_candidates)
        foreach(_assist_candidate IN LISTS _assist_candidates)
            if(NOT TARGET "${_assist_candidate}")
                continue()
            endif()
            list(FIND _assist_activated_targets
                "${_assist_candidate}" _assist_activated_index)
            if(_assist_activated_index EQUAL -1)
                continue()
            endif()

            get_target_property(_assist_imported
                "${_assist_candidate}" IMPORTED)
            get_target_property(_assist_aliased
                "${_assist_candidate}" ALIASED_TARGET)
            get_target_property(_assist_type
                "${_assist_candidate}" TYPE)
            if(NOT _assist_imported
                    AND NOT _assist_aliased
                    AND NOT _assist_type STREQUAL "INTERFACE_LIBRARY")
                add_dependencies(${_assist_group_target} "${_assist_candidate}")
            endif()
        endforeach()

        add_dependencies(assist_extlibs ${_assist_group_target})
    endforeach()
endfunction()

# Appels automatiques
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL assist_build_tree)
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL assist_finalize_exlib_warning_policy)
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL assist_finalize_exlib_build_targets)
