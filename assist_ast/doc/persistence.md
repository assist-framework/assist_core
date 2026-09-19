# Persistence model

Assist AST represents the durable intent of an Assist workflow. It does not serialize process memory and it does not try to reproduce every transient runtime detail.

The persistent model focuses on the structure a user or tool expects to survive: component identity, hierarchy, meaningful values, connections, exported interfaces, and selected parser-specific information.

## Runtime state versus document intent

A live Assist graph contains several kinds of information that should not be confused:

| Runtime information | Usually persistent? | Reason |
| --- | --- | --- |
| Node type and stable name | Yes | Required to reconstruct the workflow. |
| User-changed parameter value | Yes | Expresses configuration intent. |
| Data/signal connection | Yes | Expresses dependency/execution topology. |
| Exported block/group interface | Yes | Part of the public graph contract. |
| Current C++ pointer | No | Process-local and unstable. |
| Callback address | No | Recreated by the runtime type. |
| Current scheduler timestamp | No | Transient execution state. |
| Default value never changed | Usually not | Already defined by the component. |
| Plugin-specific document metadata | Depends | Preserved through bindings/sections when meaningful. |

This distinction is the reason Assist AST exists as a separate layer.

## Tree structure

The AST is rooted at `AstRootElement`. The root contains sections, and sections contain further AST elements. Node elements can carry attributes and nested sections.

A conceptual tree might look like:

```text
AstRootElement
└── section: model
    ├── node: RTScheduler
    │   ├── attribute: name = main_clock
    │   └── attribute: interval = 10
    ├── node: MyProcessor
    │   ├── attribute: name = process
    │   ├── attribute: input -> [source | value]
    │   └── section: ...
    └── ...
```

The concrete syntax is parser-dependent. The AST only defines the semantics of those elements.

## Attributes carry more than values

`AstAttribute` is the main representation of persistent node properties and endpoints.

An attribute may contain a literal value, but it can also store graph information:

- one or more connection paths;
- the name under which an endpoint is exported as an input proxy;
- the name under which it is exported as an output proxy;
- an input multiplex export;
- an output multiplex export.

This design avoids splitting one runtime endpoint into unrelated persistence objects when its value and graph role belong to the same semantic attribute.

## Stable connection paths

`AstConnectionPath` consists of two strings:

- `path_node`: the hierarchical path to the node that owns the endpoint;
- `node_attribute`: the endpoint name on that node.

The path is resolved against the reconstructed Assist context hierarchy.

A document therefore depends on **logical identity**, not memory identity.

### Why naming matters

If a persisted scene connects to a node named `solver` and that node is later renamed to `solver2`, the old path cannot be assumed to remain valid.

The same is true if a caller connects directly to an internal endpoint that later disappears inside a reusable block.

For durable scenes:

- keep externally referenced node names stable;
- expose stable block interfaces;
- avoid persistent dependencies on incidental internal layout.

## Exported proxies

Groups and blocks can expose internal endpoints through input and output proxies. These exports are part of the persistent model because they define how an internal graph is seen from its parent context.

The AST records the external proxy name associated with the internal attribute.

This allows a restored block to reconstruct not only its internal nodes, but also the public interface expected by connections outside the block.

## Multiplexed interfaces

Multiplexed interfaces combine several compatible internal endpoints behind one external interface.

The AST can record multiplex export names for the same reason it records proxies: the external shape of a reusable subgraph is persistent workflow intent, not a transient UI detail.

## Sections and raw source preservation

`AstSectionElement` can contain normal child elements, but it can also retain:

- a section name;
- a parser identifier;
- raw source text;
- load callbacks installed by the application/binding layer.

This makes it possible for a syntax to carry a section that is not fully interpreted by the generic AST while still preserving it across a workflow operation.

A host should distinguish between **understood semantic content** and **preserved opaque content** when presenting such sections to users.

## Element status

Each AST element has a status:

- `AST_CREATED` — produced as new content;
- `AST_RESTORED` — restored from previously loaded content;
- `AST_MERGED` — involved in a merge/incremental combination;
- `AST_MODIFIED` — changed relative to its previous state.

These states help tooling reason about how a document evolved.

They are not, by themselves, a complete version-control system. A host still decides how conflicts are shown and which side wins when incompatible changes cannot be merged automatically.

## Save modes

`AstSaveStatus` controls whether a runtime data value is written into the AST.

### Normal mode

A value is written when it has been modified and differs from its default representation.

This produces compact scenes in which explicit values usually correspond to user intent.

### Force-save mode

The current value is written regardless of modification/default state.

Use this when the file must make a value explicit—for example for reproducibility, generated fixtures, or a format whose conventions require the field.

### Force-no-save mode

The value is deliberately omitted.

This is useful for runtime-only state that should not leak into a scene.

### Loaded mode

The originally loaded string value is preserved.

This is useful when a tool wants to retain source intent even if the runtime representation could format the same value differently.

## Defaults are part of the component contract

Normal saving depends on a component's default representation. That means changing a default in a future plugin version can affect how a scene is interpreted if the value was intentionally omitted.

This is a common trade-off in concise configuration formats.

For values whose exact setting must remain stable across component versions, a host or binding can force them to be written explicitly.

## Deferred connections

Connections are not necessarily resolvable during the first pass of document loading. A source may refer to a node declared later, or a plugin may need to construct nested interfaces before the final endpoint exists.

Assist AST therefore represents restorable connections as `AstConnection` objects. They are collected from the tree and loaded after structural reconstruction.

The process is conceptually:

```text
parse syntax
    |
    v
build AST
    |
    v
create/bind runtime nodes and attributes
    |
    v
create proxies / nested interfaces
    |
    v
collect AstConnection objects
    |
    v
resolve paths and install connections
```

`AstConnection::load_connection()` remembers whether the connection has already loaded and clears/rebuilds its diagnostic stream on a retry.

## Diagnosing a failed connection

A deferred connection can fail for several different reasons:

- the referenced node path no longer exists;
- the endpoint name changed;
- the required plugin was not loaded, so the node was never created;
- a proxy/interface was not reconstructed;
- input/output directions are incompatible;
- data types or signal event types are incompatible;
- the hierarchy does not allow the requested route.

These are actionable errors. A host should preserve the diagnostic text and associate it with the scene element rather than silently discarding the edge.

## Binding runtime objects to AST elements

An `AstElement` can be bound to a runtime object together with its runtime type information. Binding is how generic save/load handlers associate the format-neutral tree with actual Assist components.

The binding layer registers behavior for categories in the Assist Core type hierarchy. The `TreeFactory` mechanism then selects an appropriate handler for the concrete runtime type.

This allows common behavior to live at a base class while specialized plugins add handling only where necessary.

## Incremental evolution

`AstParserRegistry::increment(...)` combines a previously loaded root with a newly generated root. Together with element status and cloned AST structures, this supports workflows such as:

1. load a user-maintained scene;
2. instantiate and edit the live graph;
3. add nodes generated by a tool;
4. update selected values/connections;
5. save while preserving meaningful existing document structure.

This is particularly useful for interactive editors and generated configurations where rewriting the entire file on every save would create noisy diffs or discard syntax-specific information.

## Merge behavior and conflicts

AST attributes merge values, connection paths, proxies, and multiplex information conservatively. When two non-empty values conflict, the current implementation reports a warning rather than silently pretending the values agree.

A production editor should surface such conflicts in a form appropriate for its users. The AST provides the structural evidence; it does not prescribe one universal resolution policy.

## Format independence

The AST intentionally does not encode XML tags, JSON object rules, DSL indentation, or another concrete grammar into the persistence semantics.

A parser implements two principal operations:

```text
syntax -> AstElement tree
AstElement tree -> syntax
```

Everything related to runtime creation, type hierarchy, path resolution, and connection installation remains shared.

This is what makes adding a new syntax practical: the parser does not have to reimplement the Assist graph model.

## Designing components for reliable persistence

Component and block authors can make persistence significantly more robust by following a few rules:

- use stable, descriptive endpoint names;
- provide meaningful defaults;
- avoid using saved runtime-only values as configuration;
- expose block internals through a stable public interface;
- register persistence behavior with the plugin that owns specialized types;
- make conversion nodes explicit where representations differ;
- preserve diagnostic information when a saved path cannot be restored.

A workflow that is clear in the live graph is usually easier to persist correctly.
