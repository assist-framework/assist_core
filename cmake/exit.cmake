# ===========================================================
#  Dynamic neutralization of CMake commands/macros after exit()
# ===========================================================

# Global variable that stores names to discard on exit
set(_DISCARD_ON_EXIT_LIST "" CACHE INTERNAL "List of macros/commands to discard after exit")

# -----------------------------------------------------------
# Macro: discard_on_exit(<name>)
# Adds a command/macro name to the global discard list
# -----------------------------------------------------------
macro(discard_on_exit name)
    list(APPEND _DISCARD_ON_EXIT_LIST "${name}")
    # Keep it global using the internal cache
    set(_DISCARD_ON_EXIT_LIST "${_DISCARD_ON_EXIT_LIST}" CACHE INTERNAL "List of macros/commands to discard after exit")
endmacro()

# -----------------------------------------------------------
# Macro: exit()
# Neutralizes all commands/macros listed in _DISCARD_ON_EXIT_LIST
# -----------------------------------------------------------
macro(exit)
    # message(STATUS "[post] Neutralizing macros on exit...")

    foreach(_fn IN LISTS _DISCARD_ON_EXIT_LIST)
        # Dynamically generate an empty macro definition
        macro(${_fn})
        endmacro()
        # file(WRITE "${CMAKE_BINARY_DIR}/_tmp_noop.cmake" "${_code}")
        # include("${CMAKE_BINARY_DIR}/_tmp_noop.cmake")
    endforeach()

    # Clean up temporary file
    # file(REMOVE "${CMAKE_BINARY_DIR}/_tmp_noop.cmake")

    # message(STATUS "[postd] Neutralization done for: ${_DISCARD_ON_EXIT_LIST}")
endmacro()
