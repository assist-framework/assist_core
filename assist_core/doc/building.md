# Building and modularity

Assist is designed as a family of CMake targets rather than a single indivisible executable. Assist Core is the foundational shared library; Assist AST is an optional plugin-layer library that depends on it.

## Requirements

The current libraries use:

- a C++20 compiler;
- CMake 3.5 or newer as declared by the library projects;
- the wider Assist build orchestration for plugin discovery, dependency activation, output layout, and generated package metadata.

The CMake files in this repository are primarily module definitions. The top-level Assist workspace is expected to load `cmake/assist.cmake`, establish its global build, and then add this repository. Consequently, configuring this directory in isolation may not reproduce the intended Assist build.

## The Assist build model

The build layer scans declared targets and separates external dependencies from other Assist targets. After all modules have been discovered, it activates targets whose dependencies can be satisfied. Targets with missing dependencies remain excluded and receive a generated explanation instead of preventing every unrelated module from building.

This is central to Assist's modular philosophy: a workstation can build the subset supported by its installed SDKs and libraries, while richer environments activate additional integrations.

## Plugins

`add_assist_plugin(...)` marks a directory for plugin-aware activation. Activated plugin targets are built into the common Assist output layout and receive generated CMake package files. The build also places a marker in the plugin directory so the runtime can discover the module.

Some modules can additionally declare autoload information. This is collected into an `_autoload` file in the generated library directory, allowing the surrounding application to load selected capabilities automatically.

## Generated layout

The orchestration uses the build tree as a self-contained runtime layout:

```text
<binary directory>/
├── install/
│   ├── bin/          # executables
│   └── lib/
│       ├── plugins/  # plugin markers
│       └── _autoload
└── lib/
    └── assist/       # generated CMake package metadata
```

Runtime search paths are configured relative to the executable and library locations. This makes the generated installation tree easier to move and test without relying on system-wide installation.

## Selecting modules

The build helpers can add search paths and ignore directories or target-name patterns. These controls are useful for platform-specific builds, minimal distributions, and development environments where an optional dependency is intentionally unavailable.

At configure time, review the `FOUND`, `ACTIVATE`, and disabled-target messages. They explain which parts of the workspace were discovered, which became active, and which dependency prevented a module from participating.

## Consuming the libraries

Within the Assist workspace, modules declare normal target dependencies. `assist_ast`, for example, finds and links `assist_core`. The orchestration defers internal linking until the dependency graph has been resolved and propagates the required include paths to activated targets.

For downstream packaging, rely on the generated target and config files from the complete Assist build rather than copying individual shared libraries. Plugins often depend on registration performed when their library is loaded, so build-time and runtime discovery are both part of the integration.

