# Assist Core and AST

Assist is a modular framework for building interactive technical applications as explicit, inspectable graphs of reusable components. Instead of hiding data dependencies, execution order, configuration, and composition inside one large application, Assist gives each of them a first-class representation.

This repository contains the two foundational layers shared by the rest of the Assist ecosystem:

- **Assist Core** is the live runtime model. It defines nodes, typed data, parameters, links, signals, tasks, hierarchical contexts, groups, blocks, factories, scheduling, and runtime services.
- **Assist AST** is the persistence and interchange model. It represents the meaningful structure of a live graph independently of any specific file syntax, so workflows can be loaded, saved, compared, merged, generated, and incrementally updated.

Together they provide the common language on which graphical editors, simulation plugins, robotics interfaces, visualization modules, Python bindings, parsers, and other domain-specific integrations can be built.

## The Assist philosophy

Assist is intended for applications in which many specialized libraries must cooperate without turning the application into a monolithic program. Typical examples include real-time simulation, robotics, medical applications, acquisition pipelines, visualization, and hardware-in-the-loop systems.

The framework is organized around a few principles:

1. **The graph is an executable model of the application.** Components and their dependencies remain visible at runtime instead of disappearing into initialization code.
2. **State and execution are different concerns.** Typed data connections describe *what depends on what*; signals and task inputs describe *when work happens*.
3. **Components are self-describing.** Names, descriptions, parameters, ports, connections, runtime type information, and logs can be discovered by generic tools.
4. **Hierarchy is part of the model.** Groups help organize evolving graphs, while blocks provide stable reusable subgraphs with deliberately exposed interfaces.
5. **Composition is preferred over central integration code.** A new capability is normally introduced as a plugin containing components and registrations rather than by modifying the core application.
6. **Configuration should express intent.** Defaults live in components; saved workflows can focus on values and connections that the user actually changed.
7. **Persistence is separated from execution.** The live C++ graph is not itself the file format. Assist AST captures durable structure and lets independent parsers define concrete syntaxes.

This separation is especially useful for experimentation: algorithms can be replaced, a subgraph can be reorganized, a UI can be changed, or a workflow can be generated programmatically without redefining the underlying application model.

## A mental model

A simplified Assist workflow can be read as two superimposed graphs:

```text
DATA / STATE

  Source data ─────> Processing input ─────> Result
       │                    │
       └── parameters ──────┘

EXECUTION / EVENTS

  Scheduler ──signal──> Processing task ──signal──> Consumer task
```

The first graph makes dependencies explicit and type-checked. The second makes triggering and ordering explicit. A task can additionally declare requirements—such as mandatory connections or valid input data—so that it only subscribes to its execution inputs when its prerequisites are satisfied.

As the workflow grows, nodes can be nested:

```text
Root context
├── Device
├── Processing group
│   ├── Preprocess
│   ├── Solver
│   └── Monitor
└── Reusable block
    ├── internal nodes ...
    └── selected ports exposed as the block interface
```

The same hierarchy is used by persistence tools to create stable paths and by editors to present large systems at an understandable scale.

## Repository structure

```text
assist_core/
├── assist_core/        # live graph and runtime services
│   ├── src/
│   └── doc/
├── assist_ast/         # persistent graph representation and bindings
│   ├── src/
│   └── doc/
└── cmake/assist.cmake  # Assist workspace build orchestration
```

Assist Core can exist without a particular editor or scene syntax. Assist AST depends on Assist Core and adds the representation needed by loaders, writers, editors, and conversion tools.

## Documentation

### Start here

- [Assist Core overview](assist_core/README.md) — what the runtime provides and how its pieces fit together.
- [Core concepts](assist_core/doc/concepts.md) — the design model: nodes, data, links, tasks, validity, hierarchy, and introspection.
- [Working with a graph](assist_core/doc/workflows.md) — the lifecycle of a workflow from component selection to execution and debugging.

### Runtime and integration

- [Runtime services and built-in components](assist_core/doc/runtime-services.md) — scheduler, timing, type conversion, factories, plugin loading, files, and diagnostics.
- [Building and modularity](assist_core/doc/building.md) — how the Assist CMake workspace discovers, activates, builds, and loads modules.

### Persistence

- [Assist AST overview](assist_ast/README.md) — why the persistence model is separate from the runtime.
- [Persistence model](assist_ast/doc/persistence.md) — AST elements, connection paths, save policy, merge state, and deferred connections.
- [Using Assist AST in an application](assist_ast/doc/workflows.md) — loading, saving, parser discovery, incremental updates, and error handling.

## What belongs in the core—and what does not

The core deliberately defines infrastructure rather than one application domain. It supplies a common vocabulary for graphs and a small collection of general services. Domain algorithms, GUI widgets, hardware drivers, simulation engines, language bindings, and concrete scene formats are expected to live in other plugins.

That boundary has two benefits. First, a minimal Assist application does not need to carry every integration. Second, plugins from very different domains can still be composed because they use the same graph, task, data, and persistence contracts.

## Build expectations

The libraries use C++20 and are designed to participate in the wider Assist CMake workspace. The repository-level `CMakeLists.txt` adds `assist_core` directly and registers `assist_ast` through the Assist plugin mechanism. The workspace orchestration handles optional dependency activation, generated package metadata, output layout, and runtime plugin discovery.

See [Building and modularity](assist_core/doc/building.md) before treating this repository as an isolated conventional CMake project.

## Project status

Assist is an evolving framework. This documentation describes the architecture present in this repository; the complete set of components, parsers, graphical tools, and external integrations depends on the plugins included by the surrounding Assist distribution.
