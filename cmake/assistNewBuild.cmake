# ============================================================
#  Assist build orchestration entry point
#
#  This script coordinates two sequential CMake passes:
#  1️⃣  The "main" pass (regular configure)
#       - Invoked by the project’s main CMakeLists.txt
#       - Triggers a separate prebuild run of CMake to discover
#         plugin dependencies and generate assist_build.cmake
#
#  2️⃣  The "prebuild" pass (dependency introspection)
#       - Executed automatically by the main pass in a clean build dir
#       - Re-runs CMake but discards almost all commands (add_library, etc.)
#         so that it can safely parse plugin CMake files without executing them
#       - Produces a sorted dependency list as a CMake script
#         (assist_build.cmake)
#
#  Once prebuild completes, the main pass includes assist_build.cmake,
#  loads the actual plugin tree, and then neutralizes all commands via exit().
#  This prevents any recursive includes or duplicate plugin registration.
# ============================================================

# --------------------------------------------------------
# DETECT WHICH PASS WE ARE IN
# --------------------------------------------------------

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

if(ASSIST_PREBUILD)

    function(get_build_path)
        string(REPLACE "$ENV{HOME}/" "" RELATIVE_PATH ${ARGV0})
        set(BUILD_PATH ${ASSIST_BUILD}/prebuild/assist/${RELATIVE_PATH} PARENT_SCOPE)
    endfunction(get_build_path)

    # ====================================================
    # PREBUILD PASS
    # ----------------------------------------------------
    # We are inside the secondary CMake process launched
    # by the main build. At this stage, CMake introspects
    # all plugin cmake files to collect dependency info.
    # Commands are discarded to avoid real build actions.
    # ====================================================
    include("${CMAKE_CURRENT_LIST_DIR}/assist_prebuild.cmake")

else()

    function(get_build_path)
        string(REPLACE "$ENV{HOME}/" "" RELATIVE_PATH ${ARGV0})
        set(BUILD_PATH ${ASSIST_BUILD}/build/assist/${RELATIVE_PATH} PARENT_SCOPE)
    endfunction(get_build_path)


    # ====================================================
    # MAIN PASS
    # ----------------------------------------------------
    # This is the first (normal) run of CMake.
    # It triggers a separate "prebuild" run in another
    # build directory to compute plugin dependencies.
    # ====================================================

    # ----------------------------------------------------
    # Step 1. Create an isolated directory for the prebuild
    # ----------------------------------------------------
    set(PREBUILD_DIR "${CMAKE_BINARY_DIR}/prebuild")
    file(MAKE_DIRECTORY "${PREBUILD_DIR}")

    # ----------------------------------------------------
    # Step 2. Launch a new CMake process in prebuild mode.
    # This pass will re-run CMake with ASSIST_PREBUILD=TRUE
    # so that assist_prebuild.cmake can introspect and
    # produce assist_build.cmake.
    # ----------------------------------------------------
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_SOURCE_DIR}" -B "${PREBUILD_DIR}"
                -DASSIST_PREBUILD:BOOL=TRUE
                -DASSIST_BUILD:PATH=${CMAKE_BINARY_DIR}
                -DASSIST_BUILD_FILE:FILEPATH=${CMAKE_BINARY_DIR}/assist_build.cmake
        # OUTPUT_FILE "${CMAKE_BINARY_DIR}/prebuild.log"
        # ERROR_FILE  "${CMAKE_BINARY_DIR}/prebuild.log"
        RESULT_VARIABLE PREBUILD_RESULT
    )

    # Détecte l'échec du pre-build
    if(NOT PREBUILD_RESULT EQUAL 0)
        message(FATAL_ERROR "Pre-build failed with exit code ${PREBUILD_RESULT}")
    endif()

    message(STATUS "Assist build script generated: ${CMAKE_BINARY_DIR}/assist_build.cmake")

    # ----------------------------------------------------
    # Step 3. Optionally run a small pre-include hook
    # ----------------------------------------------------
    # include("${CMAKE_CURRENT_LIST_DIR}/assist_pre.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_oldbuild.cmake")

    # ----------------------------------------------------
    # Step 4. Include the generated assist_build.cmake file.
    # This script lists all add_subdirectory() calls for
    # discovered plugins in the correct dependency order.
    # ----------------------------------------------------
    # include("${CMAKE_BINARY_DIR}/assist_build.cmake")

    # ----------------------------------------------------
    # Step 5. Register which macros should be discarded
    # once the exit() macro is invoked. This ensures that
    # after assist_build.cmake has been processed, further
    # CMake parsing in the parent project will not
    # re-add or re-configure the same plugins.
    # ----------------------------------------------------

    # include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_oldbuild.cmake")
endif()


