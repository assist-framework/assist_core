# Assist Core

Assist Core is the runtime foundation of Assist. It represents an application as a graph of named components connected by typed data paths and event paths. The library supplies the common language used by editors, plugins, schedulers, and persistence tools; domain-specific behavior is expected to live in components layered on top of it.

The goal is not merely to execute a chain of functions. Assist makes the structure of a workflow inspectable: values are parameters or data objects, dependencies are connections, execution is driven by signals and tasks, and larger assemblies can expose a deliberate public interface.

## What Assist Core provides

- **Nodes** are the visible building blocks of a workflow.
- **Parameters and data ports** hold typed state and report modifications.
- **Links** describe how data moves between components.
- **Signals and tasks** describe when work runs, independently of the data itself.
- **Groups and blocks** organize subgraphs and expose selected connections to their parent graph.
- **Factories** allow plugins to make new node and data types discoverable at runtime.
- **Schedulers and utility components** support periodic execution, sequencing, monitoring, and type conversion.

This separation is particularly useful for interactive and heterogeneous applications. A parameter can be edited by a user, a device, or a script; a task can be triggered by a timer or another component; and a graph can be reorganized without rewriting the algorithms inside its nodes.

## Documentation

- [Core concepts](doc/concepts.md) explains the vocabulary and design choices.
- [Working with a graph](doc/workflows.md) describes the user-facing lifecycle of an Assist workflow.
- [Runtime services and built-in components](doc/runtime-services.md) presents scheduling, conversions, plugins, files, profiling, and factories.
- [Building and modularity](doc/building.md) explains how Assist uses CMake and plugins.
- [Assist AST](../assist_ast/README.md) describes how live graphs are represented for persistence and tooling.

## Scope

Assist Core is intentionally a foundation rather than a complete end-user application. Graphical editors, file formats, hardware integrations, simulation systems, and language bindings are supplied by other Assist modules. This keeps the runtime small enough to reuse across different applications while preserving a consistent workflow model.
