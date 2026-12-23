# Generic Assist plugin metadata support.
#
# New code uses section/content pairs. CMake bracket arguments make multi-line
# sections readable without repeating section names or encoding section=value
# strings:
#
#   assist_create_plugin(${PROJECT_NAME}
#       description [[Interactive node editor]]
#       persistence [[view]]
#       gui [[NodeView|Node View]]
#       icon [[
# line 64 64 448 448 2 white
# circle-filled 256 256 32 cyan
# ]])
#
# Section names are deliberately opaque to the build system. Repeating a
# section appends its content. The generated file keeps the historical
# <install>/lib/plugins/<target> path for compatibility.
#
# The legacy "section=value" form is still accepted while existing plugins are
# migrated, but all new metadata should use section/content pairs.

function(_assist_plugin_metadata_append TARGET_NAME SECTION CONTENT)
    if(NOT TARGET "${TARGET_NAME}")
        message(FATAL_ERROR "assist plugin metadata: target '${TARGET_NAME}' does not exist")
    endif()

    string(STRIP "${SECTION}" _assist_section)
    if(_assist_section STREQUAL "")
        message(FATAL_ERROR "assist plugin metadata cannot use an empty section")
    endif()
    if(_assist_section MATCHES "[\r\n]")
        message(FATAL_ERROR "assist plugin metadata section names must be single-line strings")
    endif()

    # Use a hash only as an internal CMake property key. The actual section
    # remains untouched and is emitted verbatim in the INI manifest.
    string(SHA1 _assist_section_key "${_assist_section}")
    set(_assist_property "ASSIST_PLUGIN_METADATA_SECTION_${_assist_section_key}")

    get_property(_assist_section_known TARGET "${TARGET_NAME}"
        PROPERTY "${_assist_property}" SET)

    string(STRIP "${CONTENT}" _assist_content)

    if(_assist_section_known)
        get_property(_assist_existing TARGET "${TARGET_NAME}"
            PROPERTY "${_assist_property}")
        if(_assist_existing STREQUAL "")
            set(_assist_combined "${_assist_content}")
        elseif(_assist_content STREQUAL "")
            set(_assist_combined "${_assist_existing}")
        else()
            set(_assist_combined "${_assist_existing}\n${_assist_content}")
        endif()
        set_property(TARGET "${TARGET_NAME}" PROPERTY
            "${_assist_property}" "${_assist_combined}")
    else()
        set_property(TARGET "${TARGET_NAME}" APPEND PROPERTY
            ASSIST_PLUGIN_METADATA_SECTIONS "${_assist_section}")
        set_property(TARGET "${TARGET_NAME}" PROPERTY
            "${_assist_property}" "${_assist_content}")
    endif()
endfunction()

function(_assist_plugin_metadata_add_legacy TARGET_NAME ENTRY)
    string(FIND "${ENTRY}" "=" _assist_equal)
    if(_assist_equal LESS 1)
        message(FATAL_ERROR
            "assist plugin metadata legacy entry '${ENTRY}' must use section=value")
    endif()

    string(SUBSTRING "${ENTRY}" 0 ${_assist_equal} _assist_section)
    math(EXPR _assist_value_start "${_assist_equal} + 1")
    string(SUBSTRING "${ENTRY}" ${_assist_value_start} -1 _assist_value)

    if(_assist_value MATCHES "[\r\n]")
        message(FATAL_ERROR
            "legacy section=value metadata must stay single-line; use section [[...]] for multi-line content")
    endif()

    _assist_plugin_metadata_append("${TARGET_NAME}" "${_assist_section}" "${_assist_value}")
endfunction()

function(assist_plugin_metadata TARGET_NAME)
    if(ARGC LESS 2)
        return()
    endif()

    # Compatibility mode: if the first metadata argument is section=value,
    # every following argument is interpreted with the historical syntax.
    set(_assist_first_name "ARGV1")
    set(_assist_first "${${_assist_first_name}}")
    string(FIND "${_assist_first}" "=" _assist_legacy_equal)

    if(_assist_legacy_equal GREATER 0)
        set(_assist_index 1)
        while(_assist_index LESS ARGC)
            set(_assist_arg_name "ARGV${_assist_index}")
            _assist_plugin_metadata_add_legacy(
                "${TARGET_NAME}" "${${_assist_arg_name}}")
            math(EXPR _assist_index "${_assist_index} + 1")
        endwhile()
        return()
    endif()

    # New syntax: generic section/content pairs. Using ARGV<n> directly avoids
    # reparsing the content itself; CMake treats [[...]] as one argument even
    # when it spans several lines.
    math(EXPR _assist_metadata_argc "${ARGC} - 1")
    math(EXPR _assist_remainder "${_assist_metadata_argc} % 2")
    if(NOT _assist_remainder EQUAL 0)
        message(FATAL_ERROR
            "assist plugin metadata expects section/content pairs after '${TARGET_NAME}'")
    endif()

    set(_assist_index 1)
    while(_assist_index LESS ARGC)
        math(EXPR _assist_value_index "${_assist_index} + 1")
        set(_assist_section_name "ARGV${_assist_index}")
        set(_assist_value_name "ARGV${_assist_value_index}")
        _assist_plugin_metadata_append(
            "${TARGET_NAME}"
            "${${_assist_section_name}}"
            "${${_assist_value_name}}")
        math(EXPR _assist_index "${_assist_index} + 2")
    endwhile()
endfunction()

# Keep the historical macro name/API. New calls should use generic pairs:
#   assist_create_plugin(target section [[content]] section2 [[content2]])
macro(assist_create_plugin TARGET_NAME)
    assist_append_global_property(ASSIST_PLUGINS "${TARGET_NAME}")
    # ARGC is a macro placeholder rather than a normal function variable here;
    # testing ARGN directly reliably preserves bracket arguments and multiline
    # section content.
    if(NOT "${ARGN}" STREQUAL "")
        assist_plugin_metadata("${TARGET_NAME}" ${ARGN})
    endif()
endmacro()

# assist_create_plugin() is the canonical declaration API. Autoload behavior
# is represented by an [auto-load] manifest section whose lines are dependency
# names. Keep the historical helper only as a compatibility shim for older
# out-of-tree plugins; it delegates to the same manifest representation.
macro(assist_create_autoload TARGET_NAME)
    message(DEPRECATION
        "assist_create_autoload() is deprecated; use assist_create_plugin(... auto-load [[dependencies]])")
    string(REPLACE ";" "\n" _assist_autoload_dependencies "${ARGN}")
    assist_find_global_property(ASSIST_PLUGINS "${TARGET_NAME}" _assist_plugin_index)
    if(_assist_plugin_index EQUAL -1)
        assist_create_plugin(${TARGET_NAME}
            persistence [[silent]]
            auto-load "${_assist_autoload_dependencies}")
    else()
        assist_plugin_metadata("${TARGET_NAME}"
            auto-load "${_assist_autoload_dependencies}")
    endif()
endmacro()

function(assist_write_plugin_manifest TARGET_NAME)
    set(_assist_manifest_file "${ASSIST_INSTALL_PLUGINS}/${TARGET_NAME}")
    get_property(_assist_sections TARGET "${TARGET_NAME}"
        PROPERTY ASSIST_PLUGIN_METADATA_SECTIONS)

    set(_assist_manifest
        "; Assist plugin manifest - generated by CMake\n[plugin]\n${TARGET_NAME}\n")

    set(_assist_has_description FALSE)
    foreach(_assist_section IN LISTS _assist_sections)
        if(_assist_section STREQUAL "description")
            set(_assist_has_description TRUE)
        endif()

        string(SHA1 _assist_section_key "${_assist_section}")
        set(_assist_property "ASSIST_PLUGIN_METADATA_SECTION_${_assist_section_key}")
        get_property(_assist_content TARGET "${TARGET_NAME}"
            PROPERTY "${_assist_property}")

        string(APPEND _assist_manifest "\n[${_assist_section}]\n")
        if(NOT _assist_content STREQUAL "")
            string(APPEND _assist_manifest "${_assist_content}\n")
        endif()
    endforeach()

    if(NOT _assist_has_description)
        string(APPEND _assist_manifest
            "\n[description]\nAssist plugin ${TARGET_NAME}\n")
    endif()

    file(WRITE "${_assist_manifest_file}" "${_assist_manifest}")
endfunction()

macro(assist_generate_plugin TARGET_NAME)
    assist_write_plugin_manifest(${TARGET_NAME})
    set(_assist_manifest_file "${ASSIST_INSTALL_PLUGINS}/${TARGET_NAME}")

    # Preserve the historical helper target: downstream tooling may still use
    # it as a build dependency.  The manifest itself was written above during
    # CMake configuration, so this compatibility target must not be part of
    # ALL and must not touch the file on every incremental build.
    if(NOT TARGET ${TARGET_NAME}_LINK_PLUGIN)
        add_custom_target(${TARGET_NAME}_LINK_PLUGIN)
        add_dependencies(${TARGET_NAME}_LINK_PLUGIN ${TARGET_NAME})
    endif()
endmacro()
