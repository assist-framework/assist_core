\page assist_core_cmake Assist CMake Build System

# CMake Build System - Two-Phase Mechanism

## Overview

The **Assist** CMake system implements an **innovative two-phase build mechanism** that enables:
- **Automatic plugin discovery** across the project tree
- **Dependency-based activation** of plugins
- **Autoload** system for plugins
- **Incremental builds** without full reconfiguration

This system is orchestrated by `assist/lib/assist_core/cmake/assist.cmake`.

## The Two-Phase Mechanism

### Phase 1: Collection and Declaration

During the first phase, CMake traverses the project and **collects all plugins** without immediately building them.

```
Phase 1: Discovery
    │
    ├── add_assist_plugin(path/to/plugin1) ──→ Discovers plugin1
    ├── add_assist_plugin(path/to/plugin2) ──→ Discovers plugin2
    └── add_assist_plugin(path/to/plugin3) ──→ Discovers plugin3
```

**Key feature**: The `target_link_libraries()` call is **intercepted** and **deferred**:

```cmake
# When a plugin calls target_link_libraries()
macro(target_link_libraries TARGET_NAME)
    # Dependencies are NOT linked immediately!
    # They are stored for Phase 2
    assist_set_target_property(${TARGET_NAME} INTERNAL_LINK "dep1;dep2")

    # System dependencies are linked immediately
    _target_link_libraries(${TARGET_NAME} PUBLIC "system_lib")
endmacro()
```

**How it works**:
1. `add_library()` / `add_executable()` calls are intercepted
2. Targets are marked with `EXCLUDE_FROM_ALL TRUE`
3. Dependencies are classified into two categories:
   - **System dependencies**: Linked immediately (`IMPORTED`, `ALIAS`, found via `find_library`)
   - **Internal dependencies**: Stored for Phase 2 resolution

### Phase 2: Resolution and Activation

After all plugins are discovered, the **deferred function** `assist_build_tree()` executes:

```
Phase 2: Activation
    │
    ├── Analyze all collected targets
    │   └── Build dependency graph
    │
    ├── Iteratively activate targets
    │   ├── Target with no unresolved deps ──→ ACTIVATE
    │   ├── Remove from others' dependencies
    │   └── Repeat until all activable targets are done
    │
    └── Mark remaining as DISABLED
        └── (missing dependencies)
```

**The activation algorithm**:

```cmake
function(assist_build_tree)
    # 1. Initialize activable targets
    foreach(TARGET_NAME IN LISTS ASSIST_BUILD_TARGET)
        set(ACTIVABLE "${TARGET_NAME}")
        set(MISSING_DEPS "internal_dep1;internal_dep2")
    endforeach()

    # 2. Iterative activation
    while(NEW_ITERATION)
        foreach(TARGET_NAME IN LISTS ACTIVABLE_TARGETS)
            if(MISSING_DEPS IS EMPTY)
                # ACTIVATE the target!
                assist_activate_default_callback(${TARGET_NAME})

                # Remove from other targets' dependencies
                remove_from_other_deps(${TARGET_NAME})
            endif()
        endforeach()
    endwhile()
endfunction()
```

## Dependency Classification

The system classifies dependencies into three categories:

### 1. System Dependencies (Linked Immediately)

```cmake
# These are linked during Phase 1:
- IMPORTED targets
- ALIAS targets
- Libraries found via find_library()
- Real file paths
```

**Detection**:
```cmake
function(assist_sort_dependency TARGET DEP INTERNAL_VAR LINK_NOW_VAR)
    if(TARGET "${DEP}")
        get_property(IS_IMPORTED TARGET "${DEP}" PROPERTY IMPORTED)
        if(IS_IMPORTED)
            # System dependency ──→ LINK_NOW
        endif()
    endif()

    # Try find_library
    find_library(FINDLIB NAMES "${DEP}" QUIET)
    if(FINDLIB)
        # System library ──→ LINK_NOW
    endif()
endfunction()
```

### 2. Internal Dependencies (Deferred)

Dependencies that will be built within the same project:

```cmake
# These are DEFERRED to Phase 2:
- Target names that don't exist yet
- Other Assist plugins
- Local libraries being built

# Stored in: INTERNAL_LINK property
assist_set_target_property(my_plugin INTERNAL_LINK "other_plugin;assist_core")
```

### 3. Namespace Dependencies (Resolution)

Support for modern CMake imported targets:

```cmake
# Handles namespace::target syntax
target_link_libraries(my_plugin PUBLIC Qt6::Core)
# → Extracts "Core" and tries to find it
```

## Writing a Plugin CMakeLists.txt

### Minimal Plugin

```cmake
cmake_minimum_required(VERSION 3.8)
project(my_plugin)

set(CMAKE_CXX_STANDARD 20)

include_directories(src/)

file(GLOB_RECURSE SOURCES "src/*.cpp")
file(GLOB_RECURSE HEADERS "src/*.h")

add_library(${PROJECT_NAME} SHARED ${SOURCES} ${HEADERS})

# Dependencies are declared here
target_link_libraries(${PROJECT_NAME}
    PUBLIC
        assist_core           # Internal dependency (deferred)
        assist_gl             # Internal dependency (deferred)
        OpenGL::GL            # System dependency (immediate)
)

# Mark as an Assist plugin
assist_create_plugin(${PROJECT_NAME})
```

### Plugin with Autoload

```cmake
# ... same as above ...

# Register for autoload
# Format: target_name:autoload_key
assist_create_autoload(${PROJECT_NAME} "my_module")

# This writes to ${ASSIST_INSTALL_LIBS}/_autoload:
# my_plugin:my_module
```

## The Autoload System

The autoload system enables **runtime plugin loading**:

### How it Works

1. **Registration** (CMake phase):
```cmake
assist_create_autoload(my_plugin "visualization")
```

2. **File generation** (Phase 2):
```cmake
file(APPEND "${ASSIST_INSTALL_LIBS}/_autoload" "my_plugin:visualization\n")
```

3. **Runtime loading** (Application):
```cpp
// Application reads _autoload file
// Loads my_plugin.so when "visualization" module is needed
```

### Autoload File Format

```
# ${ASSIST_INSTALL_LIBS}/_autoload
plugin_name1:module_key1
plugin_name2:module_key2
...
```

## Plugin Activation Callback

When a plugin is activated in Phase 2, a **callback** is executed:

### Default Callback

```cmake
macro(assist_activate_default_callback TARGET_NAME)
    # 1. Link internal dependencies (now resolved!)
    assist_target_link_library(${TARGET_NAME})

    # 2. Include in default build
    set_property(TARGET ${TARGET_NAME} PROPERTY EXCLUDE_FROM_ALL FALSE)

    # 3. Create symlink in plugins directory
    add_custom_target(${TARGET_NAME}_LINK_PLUGIN ALL
        COMMAND ${CMAKE_COMMAND} -E create_symlink
            "$<TARGET_FILE:${TARGET_NAME}>"
            "${ASSIST_INSTALL_PLUGINS}/${TARGET_NAME}"
    )

    # 4. Generate Config.cmake
    write_config_in_file(${TARGET_NAME})

    # 5. Export targets
    _export(TARGETS ${TARGET_NAME} FILE ".../${TARGET_NAME}Targets.cmake")
endmacro()
```

### Custom Callback

You can provide a custom activation callback:

```cmake
macro(my_custom_callback TARGET_NAME)
    # Your custom activation logic
    message("Activating ${TARGET_NAME} with custom logic")

    # Don't forget to link dependencies!
    assist_target_link_library(${TARGET_NAME})
endmacro()

# Set the callback before adding plugin
assist_set_global_property(ASSIST_ACTIVATION_CALLBACK "my_custom_callback")
add_assist_plugin(path/to/plugin)
```

## Dependency Propagation

### Include Directory Handling

When a target is activated, the system automatically propagates include directories:

```cmake
function(assist_target_link_library TARGET_NAME)
    # Get deferred dependencies
    assist_get_target_property(${TARGET_NAME} INTERNAL_LINK)

    # Link them now (in Phase 2)
    _target_link_libraries(${TARGET_NAME} PUBLIC "${INTERNAL_LINK}")

    # Propagate include directories from dependencies
    foreach(DEP IN LISTS INTERNAL_LINK)
        get_target_property(DEP_INCLUDES ${DEP} INTERFACE_INCLUDE_DIRECTORIES)
        get_target_property(DEP_INCLUDES2 ${DEP} INCLUDE_DIRECTORIES)

        # Add BUILD_INTERFACE generator expression
        target_include_directories(${TARGET_NAME} PUBLIC
            "$<BUILD_INTERFACE:${DEP_INCLUDES}>"
        )
    endforeach()
endfunction()
```

## Ignoring Targets and Directories

### Ignore Specific Targets

```cmake
# In your main CMakeLists.txt
assist_ignore_target("my_test_*")     # Ignore by pattern
assist_ignore_target("old_plugin")      # Ignore specific target
```

### Ignore Directories

```cmake
# Ignore entire directories
assist_ignore_directory("*test*")
assist_ignore_directory("*/experimental/*")
```

## Advanced Features

### Search Paths

Add directories where plugins can be found:

```cmake
add_search_path("${CMAKE_CURRENT_SOURCE_DIR}/plugins")
add_search_path("${CMAKE_CURRENT_SOURCE_DIR}/contrib")

# Now you can use:
add_assist_plugin(my_plugin)  # Finds in search paths
```

### Dependency Injection

Set CMake options for dependencies before they are processed:

```cmake
setAssistOption(SOME_OPTION OFF)
setAssistPath(SOME_PATH "/opt/something")
setAssistString(SOME_STRING "value")

add_assist_plugin(depends_on_options)
```

### Package Requirements

Track find_package calls:

```cmake
find_package(Eigen3 REQUIRED)  # Tracked automatically
find_package(OpenCV QUIET)     # Tracked automatically

add_assist_plugin(my_plugin)   # Will have access to these packages
```

## Complete Example

### Project Structure

```
my_project/
├── CMakeLists.txt
├── core/
│   └── CMakeLists.txt          # Base library
├── plugin_a/
│   └── CMakeLists.txt          # Depends on core
├── plugin_b/
│   └── CMakeLists.txt          # Depends on core and plugin_a
└── utils/
    └── CMakeLists.txt          # Utility library
```

### Root CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.8)
project(MyProject)

# Include Assist build system
include(assist/lib/assist_core/cmake/assist.cmake)

# Add search paths
add_search_path("${CMAKE_CURRENT_SOURCE_DIR}")

# Phase 1: Discover all plugins
add_assist_plugin(core)
add_assist_plugin(utils)
add_assist_plugin(plugin_a)  # Will auto-resolve dependencies
add_assist_plugin(plugin_b)  # Will auto-resolve dependencies

# Phase 2 happens automatically via cmake_language(DEFER)
```

### plugin_a/CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.8)
project(plugin_a)

set(CMAKE_CXX_STANDARD 20)

file(GLOB SOURCES "src/*.cpp")
add_library(${PROJECT_NAME} SHARED ${SOURCES})

target_link_libraries(${PROJECT_NAME}
    PUBLIC
        core          # Internal, deferred
        utils         # Internal, deferred
        Eigen3::Eigen # System, immediate
)

assist_create_plugin(${PROJECT_NAME})
```

## Troubleshooting

### Plugin Not Activated

Check the disable reasons:

```
${CMAKE_BINARY_DIR}/lib/disable_targets/
├── plugin_a_Disable.cpp    # Contains missing dependencies
└── plugin_b_Disable.cpp
```

### Circular Dependencies

The system will **not** activate either plugin:

```cmake
# plugin_a depends on plugin_b
# plugin_b depends on plugin_a
# Result: both are disabled
```

### Missing Dependencies

Use `ASSIST_BUILDING_DEPENDENCIES` and `ASSIST_IMPORTED_DEPENDENCIES`:

```cmake
# Debug output
assist_get_global_property(ASSIST_BUILDING_DEPENDENCIES)
message("Internal deps: ${ASSIST_BUILDING_DEPENDENCIES}")

assist_get_global_property(ASSIST_IMPORTED_DEPENDENCIES)
message("System deps: ${ASSIST_IMPORTED_DEPENDENCIES}")
```

## Summary

| Phase | Function | Timing |
|-------|----------|--------|
| **Phase 1** | `add_assist_plugin()` → discovers targets | CMake configure |
| **Phase 1** | `target_link_libraries()` → defers internal deps | CMake configure |
| **Phase 2** | `assist_build_tree()` → activates targets | CMake deferred (end of configure) |
| **Phase 2** | `assist_target_link_library()` → links resolved deps | During activation |

This two-phase mechanism enables **modular builds** where plugins can declare dependencies without knowing if they exist yet, and the build system resolves everything at the end of configuration.
