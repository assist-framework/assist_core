set(CMAKE_INSTALL_PREFIX ${ASSIST_INSTALL_PREFIX})
set(CMAKE_INSTALL_LIBS ${ASSIST_INSTALL_LIBS})
set(CMAKE_INSTALL_BIN ${ASSIST_INSTALL_BIN})
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${ASSIST_RUNTIME_OUTPUT_DIRECTORY})

set(ASSIST_WORK_DIRECTORY "" CACHE INTERNAL "")

list(APPEND CMAKE_PREFIX_PATH "${CMAKE_BINARY_DIR}/cmake-targets")

set(ASSIST_PENDING_PLUGINS "" CACHE INTERNAL "")

macro(add_subdirectory_plugin_norm)
    get_property(_DEFINED GLOBAL PROPERTY ${ARGV1}_DEFINED SET)
    if (NOT _DEFINED)

        # --- Vérifie que toutes les dépendances sont prêtes ---
        set(all_ready TRUE)
        set(plugin_dependencies "${${ARGV1}_DEPENDENCIES}")

        foreach(dep IN LISTS plugin_dependencies)
            if(NOT TARGET ${dep})
                set(all_ready FALSE)
                break()
            endif()
        endforeach()

        if(all_ready)
            set_property(GLOBAL PROPERTY ${ARGV1}_DEFINED TRUE)

            set(directory_targets "${${ARGV1}_TARGETS}")

            string(REPLACE ";" "_" BUILD_DIR "${directory_targets}")
            # --- Toutes les dépendances sont prêtes → on build le sous-répertoire ---

            _add_subdirectory(${ARGV0} ${CMAKE_BINARY_DIR}/build/${BUILD_DIR})

            # --- Appelle la fonction d'export pour chaque target du répertoire ---
            foreach(target IN LISTS directory_targets)
                if(TARGET ${target})
                    cmake_language(CALL ${${target}_CALLBACK}
                        ${target}
                        ${${target}_PROJECT}
                        ${${target}_SOURCE_DIR}
                    )
                else()
                    message(FATAL_ERROR, "TARGET ${target} is not in the doirectory !!! ")
                endif()
            endforeach()
        endif()
    endif()
endmacro()


macro(add_subdirectory)
    # --- Récupère le chemin du plugin ---
    get_plugin_path(${ARGV0} PLUGIN_PATH)

    if(NOT EXISTS ${PLUGIN_PATH})
        message("Error : ${ARGV0} not found in search path :
                    - ${CMAKE_CURRENT_SOURCE_DIR}
                    - ${CMAKE_CURRENT_LIST_DIR}
                    - ${ASSIST_WORK_DIRECTORY}")
        return()
    endif()

    # --- Normalisation du nom du dossier ---
    string(REPLACE "/" "_" PLUGIN_NORM "${PLUGIN_PATH}")
    string(REPLACE "\\" "_" PLUGIN_NORM "${PLUGIN_NORM}")
    string(REPLACE " " "_" PLUGIN_NORM "${PLUGIN_NORM}")

    # --- Si aucune target connue, comportement natif ---
    if(NOT DEFINED ${PLUGIN_NORM}_TARGETS)
        _add_subdirectory(${ARGV})
    else()
        add_subdirectory_plugin_norm(${PLUGIN_PATH} ${PLUGIN_NORM})

        get_property(_DEFINED GLOBAL PROPERTY ${PLUGIN_NORM}_DEFINED SET)
        if (_DEFINED)
            # message("ADD SUBDIR ${PLUGIN_NORM}")
            export_all_new_targets()
        else()
            # message("APPEND PENDING ${PLUGIN_NORM}")
            list(APPEND ASSIST_PENDING_PLUGINS "${PLUGIN_PATH}")
        endif()
    endif()
endmacro()

macro(export_all_new_targets)
    # On parcourt une copie pour éviter de modifier la liste pendant la boucle
    set(_pending_copy "${ASSIST_PENDING_PLUGINS}")
    set(NEED_NEW_EXPORT FALSE)


    # message("EXPORT :::: ${ASSIST_PENDING_PLUGINS}")

    foreach(PLUGIN_PATH IN LISTS _pending_copy)

        # --- Normalisation du nom du dossier ---
        string(REPLACE "/" "_" PLUGIN_NORM "${PLUGIN_PATH}")
        string(REPLACE "\\" "_" PLUGIN_NORM "${PLUGIN_NORM}")
        string(REPLACE " " "_" PLUGIN_NORM "${PLUGIN_NORM}")

        # message("RETRY : ${PLUGIN_NORM}")

        add_subdirectory_plugin_norm(${PLUGIN_PATH} ${PLUGIN_NORM})

        get_property(_DEFINED GLOBAL PROPERTY ${PLUGIN_NORM}_DEFINED SET)
        if(_DEFINED)
            # message("REMOVE :::: ${PLUGIN_PATH}")
            list(REMOVE_ITEM ASSIST_PENDING_PLUGINS "${PLUGIN_PATH}")
            set(NEED_NEW_EXPORT TRUE)
        endif()
    endforeach()

        # Si au moins un plugin a été construit → on retente
    if(NEED_NEW_EXPORT)
        # message("REDO EXPORT")
        export_all_new_targets()
    endif()
endmacro()













macro(assist_create_autoload)
    # set(AUTOLOAD_DEPENDENCIES ${ARGN})
    # list(REMOVE_ITEM AUTOLOAD_DEPENDENCIES ${ARGV0}) # Remove the plugin itself
    #
    # set_property(GLOBAL PROPERTY ${ARGV0}_AUTOLOAD "${AUTOLOAD_DEPENDENCIES}")
endmacro(assist_create_autoload)

macro(assist_create_plugin)
    # set_property(GLOBAL PROPERTY ${ARGV0}_AUTOLOAD "PLUGIN_LINK")
endmacro(assist_create_plugin)

macro(make_plugin_link)
    # assist_create_plugin(${ARGV0})
    # make_plugin_autoload(${ARGV0})
endmacro()

macro(make_plugin_autoload)
    # get_property(AUTOLOAD GLOBAL PROPERTY ${ARGV0}_AUTOLOAD)
    #
    # if ("${AUTOLOAD}" STREQUAL "")
    #     file(REMOVE ${ASSIST_INSTALL_LIBS}/autoload/lib${ARGV0}_autoload.so)
    # elseif ("NO_AUTO_LOAD" IN_LIST AUTOLOAD)
    #     file(REMOVE ${ASSIST_INSTALL_LIBS}/autoload/lib${ARGV0}_autoload.so)
    # elseif ("PLUGIN_LINK" IN_LIST AUTOLOAD)
    #     get_target_property(target_type "${ARGV0}" TYPE)
    #     if (${target_type} STREQUAL "SHARED_LIBRARY")
    #         add_custom_target(
    #             ${ARGV0}_LINK_PLUGIN ALL
    #             COMMAND ${CMAKE_COMMAND} -P ${CMAKE_BINARY_DIR}/cmake-generated/create_assist_link.cmake ${CMAKE_INSTALL_LIBS}/lib${ARGV0}.so
    #         )
    #
    #         add_dependencies(${ARGV0}_LINK_PLUGIN ${ARGV0})
    #     endif()
    # else()
    #
    # _add_subdirectory(${CMAKE_BINARY_DIR}/autoload/${ARGV0}_autoload ${CMAKE_BINARY_DIR}/autoload/${ARGV0}_autoload/build)
    #
    # endif()
endmacro(make_plugin_autoload)

macro(add_subdirectory_target)
    add_subdirectory(${ARGN})
endmacro(add_subdirectory_target)

macro(add_assist_plugin)
    add_subdirectory(${ARGN})
endmacro(add_assist_plugin)

macro(assist_export_package)
    message([${ARGV0}])

    configure_file(${CMAKE_BINARY_DIR}/cmake-targets/config/${ARGV0}.config.cmake.in
                   ${CMAKE_BINARY_DIR}/cmake-targets/${ARGV0}Config.cmake @ONLY)

    install(
        TARGETS ${ARGV0}
        EXPORT ${ARGV0}
    )

    export(
        EXPORT ${ARGV0}
        FILE "${CMAKE_BINARY_DIR}/cmake-targets/targets/${ARGV0}Targets.cmake"
    )

    set_target_properties(${ARGV0} PROPERTIES
        ARCHIVE_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        LIBRARY_OUTPUT_DIRECTORY ${ASSIST_INSTALL_LIBS}
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_INSTALL_BIN})
endmacro(assist_export_package)













function(_my_hook_end_of_configure)
    ##Cleanup autoload and plugins that are not build by the currenct cmake !
    #This is important since autoload files may automatically load a .so that is not complied anymore and outdated
    #This typically results in a segfault
    file(GLOB_RECURSE AUTOLOAD
        "${ASSIST_INSTALL_LIBS}/autoload/*"
    )

    #Use the name of the file without extention and remove 0-3 (ie libxxxx) caracter
    #if it'(s not a build target we delete the file
    FOREACH(FILE_DEP ${AUTOLOAD})
        get_filename_component(FILE_NAME ${FILE_DEP} NAME_WE)
        string(SUBSTRING ${FILE_NAME} 3 -1 FILE_NAME)
        if (NOT TARGET ${FILE_NAME})
            file(REMOVE ${FILE_DEP})
        endif()
    ENDFOREACH()

    file(GLOB_RECURSE PLUGIN_LINKS
        "${ASSIST_INSTALL_LIBS}/plugins/*"
    )

    #Use the name of the file without extention and remove 0-3 (ie libxxxx) caracter
    #if it'(s not a build target we delete the file
    FOREACH(FILE_DEP ${PLUGIN_LINKS})
        get_filename_component(FILE_NAME ${FILE_DEP} NAME_WE)
        string(SUBSTRING ${FILE_NAME} 3 -1 FILE_NAME)
        if (NOT TARGET ${FILE_NAME}_LINK_PLUGIN)
            file(REMOVE ${FILE_DEP})
        endif()
    ENDFOREACH()
endfunction(_my_hook_end_of_configure)

cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL _my_hook_end_of_configure())
