# Core concepts

Assist uses a small set of runtime concepts to describe potentially large applications. The key to understanding the framework is not memorizing class names; it is understanding which responsibility each concept represents and why those responsibilities are kept separate.

## The graph is the application model

An Assist workflow is a hierarchy of nodes. Each node represents one responsibility: owning a value, transforming data, reacting to an event, controlling a device, running a simulation step, visualizing information, or grouping other nodes.

The graph is not merely a picture produced by the GUI. It is the live runtime structure. A generic tool can enumerate nodes, inspect their types and descriptions, list parameters and connectable endpoints, query connections, observe logs, and traverse nested contexts.

This makes the application architecture inspectable while it is running.

## Two planes: data and execution

Assist deliberately separates two questions that are often mixed together in callback-based software.

### Data plane — what depends on what?

Parameters and typed data connections describe state and dependencies. They answer questions such as:

- Where does this algorithm obtain its input?
- Which value is currently configured?
- What type is transported through this connection?
- Has the value changed?
- Is the value currently valid?

A data relationship can exist even when no task is being executed at that instant.

### Execution plane — when does work happen?

Signals and task inputs describe events and triggering. They answer different questions:

- What causes this task to run?
- Does it run periodically, after another algorithm, or after data changes?
- What is the intended event order between several stages?
- Which event type is expected by this input?

Keeping the two planes separate avoids making data access implicitly control execution. A component can consume a value without every write automatically invoking it, or deliberately subscribe to modification events when that is the desired policy.

## Nodes

`BaseNode` is the common visible object in a workflow. A node provides:

- a name unique within its parent context;
- a runtime class/template/namespace identity;
- a description supplied by its component registration;
- parameters and other connectable endpoints;
- internal framework data;
- a local log stream;
- a parent context and lifecycle hooks.

Several node categories build on that common model.

### Data nodes

A `DataNode<T>` turns a typed value into a first-class graph component. This is useful when a value deserves its own identity in the graph—for example shared state, a reusable transform, a data source, or a value that several components should observe.

### Task nodes

A `TaskNode` owns one or more local tasks. Each task can have its own trigger inputs, requirements, output signals, execution identifier, and description. This permits a single component to expose several operations without creating an artificial node for every callback.

A `SimpleTaskNode` is the common convenience case where the node itself is its single task.

## Parameters are observable configuration

A parameter is a named typed value owned by a component. It carries help text and a default representation, counts modifications, supports callbacks, and emits validity or modification events through its connectable representation.

This has several consequences:

- an editor can render configuration without component-specific UI code;
- a script can alter the same values as a GUI;
- a component can react when a parameter changes;
- the persistence layer can distinguish defaults from deliberate user changes;
- task validity can depend on parameter validity.

Parameters should therefore describe decisions that are meaningful at the component boundary rather than arbitrary implementation members.

## Data validity is a first-class state

Assist data can be present but invalid. Types may provide validity checks, and connectable data exposes validation and invalidation events.

This is different from a missing connection. A sensor may be connected but not yet have a usable measurement; a file parameter may contain a path that does not resolve; a geometric object may exist but fail a domain-specific validity condition.

Treating validity explicitly allows task requirements to express the real precondition: not simply “the input port exists,” but “the data on which this task depends is currently usable.”

## Connections are contracts

A connectable endpoint declares whether it can be used as an input, an output, or both. Before installing a connection, Assist validates the route through the context hierarchy and checks data or event compatibility.

For data, runtime type information protects the graph from accidental mismatches. For signals, event types protect task inputs from receiving an event they cannot interpret.

Connections also emit connection and disconnection events. This lets task requirements and tools react when the graph changes at runtime.

### Explicit conversion rather than hidden coercion

When two representations are meaningfully convertible but not directly compatible, the `TypeConv` component and `TypeConvFactory` make the adaptation explicit in the graph.

This is preferable to invisible coercion because the user can inspect where the representation changes, persistence can restore the same semantics, and a missing conversion registration produces a clear failure rather than a subtly different result.

## Tasks: inputs and requirements

Assist models a task with two complementary concepts.

### Inputs trigger execution

Task input policies subscribe to events such as:

- modification of data;
- a typed signal;
- any signal;
- task validation or invalidation;
- internal framework signals.

They describe *what may cause the task to execute*.

### Requirements authorize execution

Task requirement policies describe *whether execution is currently allowed*. Built-in requirements include:

- required links must be connected;
- required data must be valid;
- a component-defined condition must evaluate to true.

A task recomputes its validity when relevant state changes. When the task becomes valid, its input subscriptions are installed; when it becomes invalid, those subscriptions are removed.

Conceptually:

```text
required connections OK?
        AND
required data valid?
        AND
custom condition true?
        |
        v
   TASK VALID
        |
        +--> subscribe to trigger signals

If a requirement becomes false:
        |
        +--> unsubscribe until valid again
```

This mechanism is one of the distinctions between Assist and a simple callback graph: preconditions are represented structurally and remain inspectable.

## Signals and ordering

Signals carry events between tasks. A signal output belongs to a local task and can be connected to compatible task inputs. Internal signal machinery tracks installed inputs, requirements, and callbacks.

When several local tasks listen to the same internal signal, execution identifiers are available to preserve a defined task order. Higher-level components such as signal sequencers can make sequencing visible in the user graph when ordering is itself part of the workflow design.

Signals are not restricted to periodic execution. They can represent a completed simulation step, a new device sample, a user action, an algorithmic state change, or any domain event represented by a suitable event type.

## Contexts and hierarchy

Every graph node belongs to a `ContainerContext`. The root context owns top-level nodes. A node context owns child nodes and becomes a new namespace inside the graph.

This provides more than visual nesting:

- names are resolved within a hierarchy;
- ownership follows the graph structure;
- connections crossing boundaries can be validated;
- persistent paths can describe endpoints without C++ addresses;
- a whole subgraph can be moved or encapsulated while keeping a deliberate external interface.

## Groups organize evolving graphs

A `GroupNode` is a hierarchical container intended primarily for organization. Its `dynamic` parameter controls whether the group can expose or update proxy and multiplex interfaces dynamically.

Groups are therefore a natural tool during interactive construction. They let users reduce visual complexity without necessarily committing to a fixed reusable API.

## Blocks encapsulate reusable behavior

A `BlockNode` is also a nested context, but its purpose is stronger: it presents a subgraph as one reusable component.

Selected internal connectables can be exposed through named input and output proxies. Several internal endpoints can also be gathered into a multiplexed external interface.

A good block hides incidental internal wiring while exposing the contract a caller actually needs. Its implementation remains inspectable, but external workflows should not depend on internal node placement.

This is analogous to the relationship between a module implementation and its public API.

## Proxies and multiplexed interfaces

A connection between an internal node and an object outside its context cannot simply ignore the hierarchy. Assist exports the endpoint through the intervening context.

A **proxy** represents one internal endpoint at a context boundary. An **input proxy** carries an external input toward the internal endpoint; an **output proxy** carries an internal output outward.

A **multiplexor** groups multiple compatible proxies behind one external interface. This is useful when a block should present one conceptual input or output although several internal components participate in it.

The public graph remains compact while the detailed dependency remains available inside the block.

## Factories make the system open-ended

`ObjectFactory` is the catalogue of constructible graph components. Registered entries carry type identity and descriptions and can create concrete nodes or data without the host application containing a hard-coded switch statement.

`TreeFactory` provides a related mechanism for operations selected by runtime type hierarchy. Assist AST uses this pattern for saving, loading, resolving connectable paths, and restoring connections.

This registration model is what allows plugins to extend both the runtime vocabulary and the persistence behavior.

## Ownership and lifetime

Contexts own their nodes through shared pointers. Nodes and connectable objects also participate in framework allocation/lifetime tracking so callbacks and requirements can detach when related objects are destroyed.

Connections are therefore expected to survive normal graph editing: deleting or moving components should invalidate the relevant relationships rather than leave raw user-visible links dangling.

The practical rule for component authors is to use the framework's ownership and registration mechanisms instead of creating hidden cross-component ownership.

## Initialization happens after assembly

Constructors create a component's own members, but they should not assume that the complete workflow already exists. The graph is typically assembled, configured, and connected first. `RootContext::initContext()` and nested context initialization then call each node's `init()` method.

Use construction for local invariants; use initialization for behavior that depends on the surrounding scene.

## Introspection is a design constraint

Assist components describe themselves through common interfaces instead of depending on a particular GUI. This is why the same graph can be used by:

- a node editor;
- a command-line diagnostic tool;
- a scripting interface;
- a persistence layer;
- an automated agent;
- a runtime profiler.

When adding a component, favor explicit parameters, links, signals, requirements, descriptions, and block interfaces. Information hidden in custom glue code is information generic Assist tools cannot reason about.

## A useful rule of thumb

When deciding how to represent something in Assist:

- if it is **configuration or state**, make it data or a parameter;
- if it is **a dependency**, make it a data connection;
- if it is **a cause for execution**, make it a signal/task input;
- if it is **a precondition**, make it a task requirement;
- if it is **organizational hierarchy**, use a group;
- if it is **a reusable public abstraction**, use a block;
- if it is **domain functionality**, put it in a plugin rather than in the core.

That separation keeps large graphs understandable and is the central architectural philosophy of Assist Core.
