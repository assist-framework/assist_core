if(ASSIST_PREBUILD)
    # Inclure le script de prébuild
    include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_prebuild.cmake")
else()
    include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_build.cmake")
    return()


    # Crée un répertoire séparé pour la prébuild pour forcer l'exécution
    set(PREBUILD_DIR "${CMAKE_BINARY_DIR}/prebuild")
    file(MAKE_DIRECTORY "${PREBUILD_DIR}")

    # Lancer un cmake séparé avec prebuild=TRUE
    execute_process(COMMAND "${CMAKE_COMMAND}" -S "${CMAKE_SOURCE_DIR}" -B "${PREBUILD_DIR}"
                    -DASSIST_PREBUILD:BOOL=TRUE
                    -DASSIST_BUILD:PATH=${CMAKE_BINARY_DIR}/build
                    -DASSIST_BUILD_FILE:FILEPATH=${CMAKE_BINARY_DIR}/assist_build.cmake
                    OUTPUT_FILE "${CMAKE_BINARY_DIR}/prebuild.log"
                    ERROR_FILE  "${CMAKE_BINARY_DIR}/prebuild.log")

    message("Assist build generated in ${CMAKE_BINARY_DIR}/assist_build.cmake")

    include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_pre.cmake")

    include("${CMAKE_BINARY_DIR}/assist_build.cmake")

    include("${CMAKE_CURRENT_SOURCE_DIR}/assist/lib/assist_core/cmake/assist_post.cmake")

endif()
