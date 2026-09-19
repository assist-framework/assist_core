# Assist Core

Assist Core is the runtime foundation of Assist. It represents an application as a hierarchy of named components connected through typed state and explicit execution events.

The library is deliberately more than a node container. It provides the contracts that allow generic tools to inspect and manipulate a running application: parameters can be enumerated and edited, connections can be queried, tasks expose their inputs and requirements, nodes report logs and descriptions, and nested graphs can expose controlled interfaces to their parent context.

The result is a runtime model that can be driven by a graphical editor, a script, a file loader, an automated tool, or ordinary C++ code without changing the semantics of the components themselves.

## What Assist Core provides

At the highest level, the core contains five complementary layers:

| Layer | Purpose |
| --- | --- |
| **Model** | Nodes, data, parameters, connectable ports, signals, tasks, contexts, groups, and blocks. |
| **Execution** | Task inputs and requirements, internal signals, periodic scheduling, sequencing, and validity-aware activation. |
| **Composition** | Hierarchical contexts, exported proxies, multiplexed interfaces, and reusable blocks. |
| **Discovery** | Object factories, runtime type descriptions, conversion registration, and plugin loading. |
| **Observability** | Logs, modification counters, connection events, data validity, timing information, profiling, and diagnostics. |

Assist AST builds on these contracts to make the same graph persistent.

## The central idea: explicit application structure

A conventional application often accumulates implicit dependencies:

```text
callback -> reads global state -> calls solver -> updates display -> maybe sends command
```

Assist encourages those relationships to become explicit:

```text
[Acquisition] --data--> [Solver] --data--> [Display]
       |                    |
       +----signal---------> task

[Scheduler] --signal------> task
```

The distinction matters because an editor or debugging tool can answer useful questions without understanding the implementation of every component:

- Which node produces this value?
- Which tasks depend on this signal?
- Why is this task currently invalid?
- Which connection crosses a group boundary?
- Which parameters differ from their defaults?
- Which plugin registered this kind of component?
- How often is a periodic callback actually running?

That level of introspection is a core design goal rather than a feature added by the GUI.

## Nodes and component types

`BaseNode` is the common graph object. Every node has a name, a parent context, parameters, internal data, runtime type information, a description, and a local log stream.

Specialized node families add behavior:

- **`DataNode<T>`** makes a typed value itself a graph component.
- **`TaskNode`** owns one or more executable local tasks and data/signal endpoints.
- **`SimpleTaskNode`** is the convenient case where the node itself is its single task.
- **`GroupNode`** owns a nested graph intended primarily for organization and interactive composition.
- **`BlockNode`** owns a nested graph whose external interface is deliberately exported and therefore suitable for reusable compositions.
- **`BlockTaskNode`** combines block encapsulation with task behavior.

Plugins normally register concrete classes derived from these foundations in the object factory so applications can enumerate and instantiate them generically.

## State: parameters and data

Assist uses typed data objects for configuration and runtime state. A data object tracks its current value, validity, modification count, runtime type, and string representation when the type supports serialization.

Parameters are the most visible form of state. A `Params<T>` belongs to a component, has a name and help text, carries a default value, supports callbacks, and can also become connectable. Editing a parameter therefore remains observable to the rest of the graph rather than being an opaque member assignment.

Data validity is distinct from data existence. Types may provide their own validity logic, and task requirements can use validity signals to enable or disable execution automatically.

## Data connections

Connectable data endpoints define whether they accept input, produce output, or do both. Connections are checked before installation. The checks include the graph path and compatible runtime data types; incompatible connections are rejected with diagnostic text instead of being silently coerced.

Assist also supports list connections for one-to-many or many-to-one data topologies and explicit conversion components for cases where two useful representations are not directly compatible.

The important design rule is that a data edge documents a dependency. Consumers do not need to know where a producer obtained its value, and producers do not need to know who is using it.

## Execution: signals, task inputs, and requirements

Execution is represented separately from data dependencies.

A task can subscribe to several kinds of input:

- modification of data or parameters;
- a typed signal;
- any signal regardless of its event type;
- internal framework events such as task validation or invalidation.

A task can also declare requirements. The core currently provides policies for mandatory connections, valid data, and arbitrary component-defined conditions.

This produces an important runtime behavior: **execution inputs are installed only while the task is valid**. If a required link is disconnected or required data becomes invalid, the task can automatically stop reacting to incoming events. When the requirement is satisfied again, the subscriptions are restored.

That mechanism makes preconditions visible and reusable instead of scattering defensive `if` statements throughout event callbacks.

## Hierarchy: contexts, groups, blocks, proxies

Every node belongs to a `ContainerContext`. The root context owns top-level nodes; groups and blocks are themselves nodes and contexts, so hierarchy can continue recursively.

Connections crossing a context boundary are represented through exported interfaces:

- an **input proxy** exposes an internal connectable as an input of the containing group or block;
- an **output proxy** exposes it as an output;
- a **multiplexed interface** gathers several compatible internal endpoints behind one external endpoint.

Groups and blocks differ in intent. A group can allow dynamic export as the graph evolves. A block returns `false` for dynamic export and is designed around an intentional public interface. In practice, groups are useful while organizing and exploring a graph; blocks are the stronger abstraction when the subgraph should be reused as a component.

## Lifecycle

A typical runtime follows this order:

1. Libraries and plugins are loaded; their static registrations populate factories and conversion registries.
2. Nodes are created and inserted into a root or nested context.
3. Parameters are configured and data/signal connections are established.
4. Task requirements determine whether each task is currently executable.
5. After the complete graph is assembled, context initialization calls each node's `init()` method.
6. Schedulers, signal sources, user actions, devices, or data modifications drive task callbacks.
7. Runtime changes to values, validity, connections, hierarchy, and logs remain observable by tools.
8. Assist AST can map the graph to a persistent representation when a save operation is requested.

Components should therefore avoid assuming that their full neighborhood exists in their C++ constructor. `init()` is the natural point for work that depends on the completed scene.

## Extending Assist

Most application-specific functionality belongs in plugins. A plugin can contribute:

- new task or data nodes;
- new data types;
- conversions between types;
- blocks assembling existing components;
- AST bindings or parsers;
- integrations with external libraries.

Because registration is runtime-visible, an editor does not require a hard-coded list of every component it may encounter.

## Documentation guide

- [Core concepts](doc/concepts.md) develops the mental model in detail.
- [Working with a graph](doc/workflows.md) follows a workflow through creation, connection, execution, debugging, and evolution.
- [Runtime services and built-in components](doc/runtime-services.md) covers schedulers, conversions, factories, plugin loading, paths, timing, and built-in utility nodes.
- [Building and modularity](doc/building.md) explains the CMake and runtime plugin model.
- [Assist AST](../assist_ast/README.md) explains persistence and format-independent workflow representation.

## Scope

Assist Core intentionally does not define a particular GUI, scene syntax, simulation engine, device protocol, or scripting language. It defines the application model those systems share. This keeps the runtime reusable while allowing specialized modules to evolve independently.
