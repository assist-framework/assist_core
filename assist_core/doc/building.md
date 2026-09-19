# Building and modularity

Assist is designed as a modular CMake workspace rather than one indivisible executable. `assist_core` is the foundational shared library; `assist_ast` is an additional library registered through the Assist plugin mechanism and linked against the core.

Understanding the build model is important because module discovery, dependency activation, runtime layout, and plugin loading are connected.

## Requirements

The modules in this repository declare:

- C++20;
- CMake 3.5 or newer in their local project files;
- integration with the wider Assist CMake orchestration in `cmake/assist.cmake`.

The local `CMakeLists.txt` files describe targets, but the surrounding Assist workspace adds behavior such as deferred internal dependency resolution, optional target activation, plugin markers, generated package metadata, and runtime output layout.

Configuring one subdirectory in isolation may therefore compile a library while missing the assumptions used by a complete Assist distribution.

## Repository-level targets

At repository level:

```cmake
add_subdirectory(assist_core)
add_assist_plugin(assist_ast)
```

`assist_core` is always added as the base library. `assist_ast` participates in plugin-aware activation and declares `assist_core` as a required dependency.

This pattern illustrates the intended layering: foundational contracts live low in the dependency graph, while optional capabilities can be activated when their requirements are available.

## Why Assist wraps part of CMake

Large technical applications often combine many optional SDKs: robotics middleware, simulation engines, rendering libraries, hardware drivers, Python, CUDA, or vendor-specific APIs.

A conventional top-level build frequently makes one missing dependency fatal to the entire project. Assist instead records discovered targets and separates dependencies into two broad categories:

- **system/imported dependencies**, which can be linked immediately;
- **Assist-internal dependencies**, which may be discovered later in the workspace.

After discovery, the orchestration can activate targets whose dependency graph is satisfiable and leave unsupported optional modules disabled.

This supports one source workspace on machines with different capability sets.

## Discovery and activation

The build emits status information for modules as it analyzes them. The important distinction is between a module being **found** and being **active**.

A found target exists in the source tree. An active target has all required dependencies available and is included in the actual build.

When a target is disabled, the build records the dependency that prevented activation rather than necessarily aborting every unrelated module.

When diagnosing a missing plugin at runtime, first confirm that it was actually activated at configure time.

## Plugin-aware modules

`add_assist_plugin(...)` marks a directory as participating in the Assist plugin mechanism.

For an activated plugin, the build can generate the runtime metadata required for discovery and place the resulting target in the common output layout.

The plugin mechanism matters because runtime registration often happens when the shared library is loaded. Building a library is only the first half of integration; the runtime must also be able to find and load it.

## Autoload metadata

Modules may contribute autoload information. The build collects this into an `_autoload` file in the generated library layout.

At runtime, `PluginRepository` can process that metadata after prerequisite libraries become available.

Use autoload for capabilities that should normally be present without explicit user action. Keep optional or heavy integrations explicit when automatic loading would increase startup cost or introduce unnecessary dependencies.

## Generated runtime layout

The orchestration constructs a self-contained build/install tree similar to:

```text
<binary directory>/
├── install/
│   ├── bin/                 # executables
│   └── lib/
│       ├── plugins/         # plugin discovery markers
│       └── _autoload        # generated autoload metadata
├── lib/
│   ├── assist/              # generated CMake package/config metadata
│   └── disable_targets/     # information about disabled targets
└── build/                   # Assist internal build paths
```

Runtime search paths are configured relative to the executable/library location using `$ORIGIN`-based RPATH entries on the current GNU/Linux setup.

That makes the generated tree convenient for local development and relocation without requiring every Assist library to be installed globally.

## Search paths

The orchestration supports additional Assist search paths. These allow one workspace to discover plugins or modules located outside the immediate source tree.

Use explicit search paths instead of copying plugin sources into arbitrary directories. A reproducible workspace should make it clear where each module came from.

## Internal target linking

Assist wraps `target_link_libraries` so internal dependencies can be deferred until the workspace has been analyzed.

System libraries and imported CMake targets are linked normally. Dependencies identified as Assist-built targets are recorded and resolved when the internal dependency graph is activated.

For plugin authors, the usual rule remains simple: declare the target dependencies your code genuinely needs. The orchestration handles when those dependencies become available.

## Generated package metadata

Activated Assist targets receive generated CMake package information under the build tree. Other modules can then use normal-looking `find_package(...)` declarations against the workspace-generated packages.

For example, `assist_ast` contains:

```cmake
find_package(assist_core REQUIRED)
target_link_libraries(assist_ast assist_core)
```

The broader build environment makes `assist_core` discoverable in the generated workspace package layout.

## Runtime registration and linking are different

A frequent source of confusion in plugin systems is assuming that successful linking automatically means all runtime factories are populated.

There are two distinct questions:

1. **Could the plugin be built and linked?**
2. **Was the plugin library loaded into the running process so its registrations executed?**

A workflow may fail to find a node or parser even though the corresponding `.so` exists if the library was never loaded.

When debugging missing runtime capabilities, inspect both the CMake activation state and the `PluginRepository` loading state.

## Adding a new core-side module

A well-behaved module should:

1. declare a focused target;
2. state its external and Assist-internal dependencies precisely;
3. avoid depending on unrelated optional plugins;
4. register runtime capabilities from the module that owns them;
5. provide component descriptions suitable for discovery tools;
6. keep runtime assets relocatable where practical;
7. fail activation cleanly when an optional SDK is unavailable.

This keeps the global dependency graph sparse and makes partial Assist distributions practical.

## Building portable projects

The current orchestration and plugin repository contain GNU/Linux-specific assumptions, notably `$ORIGIN`, `dlopen`, and ELF loaded-library inspection.

Porting Assist to another platform is therefore more than compiling the C++ classes. The platform layer must provide equivalents for:

- runtime shared-library discovery/loading;
- relocatable runtime search paths;
- possibly ABI-aware casts;
- executable-relative file lookup.

The graph model itself is substantially more platform-neutral than these integration services.

## Practical troubleshooting

### A target is present in the source tree but not built

Check the configure output for its activation state and missing dependency. A discovered target may intentionally remain excluded from the default build.

### A plugin library was built but components are missing

Check whether the runtime discovered and loaded the plugin. Factory registration commonly occurs during shared-library loading.

### `find_package` works in the Assist build but not elsewhere

The complete Assist workspace generates package metadata in its build tree. An unrelated external project will not automatically know that location. Consume the exported/generated package configuration from the complete build rather than copying individual `.so` files.

### The application starts but cannot find runtime libraries

Inspect the generated `install/bin` and `install/lib` layout and the runtime RPATH assumptions. Moving only the executable without its sibling libraries defeats the relocatable layout.

### One optional dependency breaks many targets

Review whether the dependency was attached too high in the module graph. Optional integrations should normally live in their own plugin so unrelated components remain activatable.

## Design principle

The build system follows the same philosophy as the runtime graph: **dependencies should be explicit and local**.

A plugin should state what it requires, the workspace should activate what the machine can support, and the runtime should load only the capabilities that need to participate in the application.
