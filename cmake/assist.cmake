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

if(DEFINED ASSIST_NEW_BUILD)

    # --------------------------------------------------------
    # DETECT WHICH PASS WE ARE IN
    # --------------------------------------------------------

    if(ASSIST_PREBUILD)
        # ====================================================
        # PREBUILD PASS
        # ----------------------------------------------------
        # We are inside the secondary CMake process launched
        # by the main build. At this stage, CMake introspects
        # all plugin cmake files to collect dependency info.
        # Commands are discarded to avoid real build actions.
        # ====================================================
        include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_prebuild.cmake")

    else()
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
            OUTPUT_FILE "${CMAKE_BINARY_DIR}/prebuild.log"
            ERROR_FILE  "${CMAKE_BINARY_DIR}/prebuild.log"
        )

        message(STATUS "Assist build script generated: ${CMAKE_BINARY_DIR}/assist_build.cmake")

        # ----------------------------------------------------
        # Step 3. Optionally run a small pre-include hook
        # ----------------------------------------------------
        include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_pre.cmake")

        # ----------------------------------------------------
        # Step 4. Include the generated assist_build.cmake file.
        # This script lists all add_subdirectory() calls for
        # discovered plugins in the correct dependency order.
        # ----------------------------------------------------
        include("${CMAKE_BINARY_DIR}/assist_build.cmake")

        # ----------------------------------------------------
        # Step 5. Register which macros should be discarded
        # once the exit() macro is invoked. This ensures that
        # after assist_build.cmake has been processed, further
        # CMake parsing in the parent project will not
        # re-add or re-configure the same plugins.
        # ----------------------------------------------------

        include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/exit.cmake")
        discard_on_exit(add_search_path)
        discard_on_exit(assist_create_plugin)
        discard_on_exit(include)
        discard_on_exit(add_subdirectory)
        discard_on_exit(target_link_libraries)
        discard_on_exit(message)
        discard_on_exit(find_package)
        discard_on_exit(project)
        discard_on_exit(add_library)
        discard_on_exit(add_executable)
        discard_on_exit(install)
        discard_on_exit(add_sofa_plugin)
        discard_on_exit(add_assist_plugin)
        discard_on_exit(add_ros2_plugin)
        discard_on_exit(setAssistString)
        discard_on_exit(setAssistOption)
        discard_on_exit(add_sofa)
        discard_on_exit(make_plugin_link)
        discard_on_exit(setRos2Distrib)
        discard_on_exit(target_compile_options)


        # ----------------------------------------------------
        # Step 7. Neutralize all registered macros and stop here.
        # After exit() runs, most CMake commands are replaced
        # with no-op macros so that the parent’s parsing
        # continues cleanly without duplicating the plugins.
        # ----------------------------------------------------
        exit()

        # include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_oldbuild.cmake")
    endif()

else()
    # ========================================================
    # LEGACY BUILD SYSTEM
    # --------------------------------------------------------
    # Fallback mode for backward compatibility.
    # This uses the old monolithic assist build logic.
    # ========================================================
    message("Using legacy Assist build system (compatibility mode)")
    include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_oldbuild.cmake")
endif()
