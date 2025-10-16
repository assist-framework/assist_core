if(DEFINED ASSIST_NEW_BUILD)
    include("${CMAKE_CURRENT_LIST_DIR}/assistNewBuild.cmake")
else()
    # ========================================================
    # LEGACY BUILD SYSTEM
    # --------------------------------------------------------
    # Fallback mode for backward compatibility.
    # This uses the old monolithic assist build logic.
    # ========================================================
    message("Using legacy Assist build system (compatibility mode)")
    include("${CMAKE_CURRENT_LIST_DIR}/assist_oldbuild.cmake")
endif()
