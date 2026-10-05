# Plugin manifest support extends the generic macros from assist.cmake before
# any Assist plugin in this package is declared.
include(${CMAKE_CURRENT_LIST_DIR}/cmake/plugin_metadata.cmake)

add_subdirectory(assist_core)
add_assist_plugin(assist_ast)
