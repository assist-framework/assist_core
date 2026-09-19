# Using Assist AST in an application

Assist AST normally sits between a host application and the live Assist Core graph. End users encounter it when they open, save, import, export, update, compare, or generate workflows.

A robust integration should treat parsing, runtime reconstruction, and connection restoration as distinct stages. That separation is what allows useful error reporting when only one part of a scene cannot be restored.

## The complete load pipeline

A typical load operation has six conceptual stages.

### 1. Select a parser

Choose a registered parser by:

- explicit parser name;
- filename extension;
- full filename through the parser registry.

Do this before altering the current runtime scene. If no parser is available, report the unsupported format without partially replacing the graph.

### 2. Parse into AST elements

The parser reads the concrete syntax and creates an `AstRootElement` containing sections, nodes, attributes, and any syntax-preserving auxiliary elements.

At this point, the operation is still about document structure—not runtime execution.

### 3. Create and bind runtime objects

Registered AST load handlers walk the tree and create corresponding Assist Core objects through the runtime factories.

This stage depends on the required component plugins already being loaded. If a scene references a class that is not registered, the host should report the missing component/plugin explicitly.

### 4. Restore values and public interfaces

Attributes configure runtime values and reconstruct proxy/multiplex exports needed by nested groups and blocks.

This stage establishes enough hierarchy for saved paths to become resolvable.

### 5. Resolve deferred connections

The root collects `AstConnection` objects and attempts to load them after the structural pass.

A connection failure should not be reduced to “scene loading failed.” Preserve the per-connection diagnostic so the user can distinguish a renamed node, type mismatch, missing endpoint, or unavailable plugin.

### 6. Initialize the runtime graph

Once the scene has been reconstructed and connections installed, the host can initialize the Assist context and start the normal runtime lifecycle.

Do not initialize components before the load process has created the neighborhood they expect to inspect.

## Recommended host behavior on partial failure

A real scene loader must decide what to do when parsing succeeds but reconstruction is incomplete.

Useful strategies include:

- load the recoverable part and mark unresolved elements clearly;
- keep the previous scene active until the new scene validates completely;
- open the AST in an editor without executing it;
- offer a diagnostic report listing missing plugins/components/connections.

What should be avoided is silent data loss. If a node or connection could not be restored, the user should know that the live graph no longer exactly represents the source document.

## Saving a workflow

Saving performs the reverse transformation.

A typical save pipeline is:

1. traverse the live Assist graph;
2. select registered AST save handlers by runtime type;
3. create sections, node elements, and attributes;
4. record meaningful values according to save policy;
5. translate live connections into stable hierarchical paths;
6. record proxy and multiplex exports;
7. optionally increment/merge with previously loaded AST content;
8. ask the selected parser to write the resulting tree.

This separation lets one live graph be written through different syntax plugins without changing the components themselves.

## Choosing between full and incremental saving

`AstWriteOptions` can retain a previously loaded model and view and controls whether the model is written incrementally.

A **full save** is appropriate when:

- producing a generated fixture;
- exporting to another format;
- canonicalizing a scene;
- the source syntax does not need preservation.

An **incremental save** is useful when:

- users maintain scene files by hand;
- parser-specific/raw sections should be preserved;
- minimizing unrelated diffs matters;
- the current graph evolved from a loaded document rather than being generated from scratch.

A host can expose these as different commands if their semantics matter to users—for example, “Save” versus “Export canonical scene.”

## Parser discovery

`AstParserRegistry` exposes registered parsers by name and extension.

A user-facing application should query the registry when building its format chooser instead of hard-coding an assumed list of extensions.

This is important because parser availability is plugin-dependent. A minimal runtime and a development workstation may support different formats.

## Parser registration

A concrete parser supplies its name and extension and implements:

```cpp
bool read(std::istream&, AstElement* root);
bool write(std::ostream&, const AstElement* element, unsigned indent);
```

Registration makes the parser available to the registry factory.

The parser should focus on syntax. Runtime object creation, type dispatch, and graph connection semantics belong in the AST binding/runtime layers.

## Integrating custom runtime types

A plugin that introduces new runtime types should consider persistence at the same time it considers factory registration.

If the type can be handled entirely through existing base-class behavior, no specialized AST handler may be necessary. If it introduces new persistent structure, register the corresponding save/load behavior in the plugin that owns the type.

This keeps knowledge local:

```text
plugin
├── runtime component
├── object-factory registration
├── optional type conversions
└── optional AST binding/parser support
```

The core application then remains independent of the plugin's domain.

## Designing scenes that survive refactoring

Persistence cannot make every arbitrary refactor transparent. A document references logical names and interfaces, so those contracts should be treated deliberately.

### Stable node names

If an external connection points to a named node, renaming that node changes the persistent path.

### Stable block interfaces

Callers should depend on exported block ports rather than internal child names whenever the subgraph is meant to be reusable.

### Explicit conversions

If a type conversion is required, persist the conversion node rather than relying on a host-specific implicit rule.

### Explicit plugin dependencies

A deployment that opens the scene must load the plugins that register all required component classes, conversions, bindings, and parsers.

## Working with raw/preserved sections

Some parsers may preserve raw source inside an `AstSectionElement`. This is useful when a scene contains content outside the generic Assist model or when exact source preservation matters.

A host should decide whether such content is:

- editable as structured AST;
- editable only as raw text;
- read-only but preserved;
- discarded during canonical export.

Do not imply that preserved text has been semantically validated if the application only carried it through unchanged.

## Incremental updates

An incremental workflow can be understood as a comparison between two models:

```text
previously loaded AST
          +
current live graph -> newly generated AST
          |
          v
      increment / merge
          |
          v
AST for writing
```

Element status can help tools highlight what was restored, created, merged, or modified.

This is useful for graphical editors that want to update a document without erasing information unrelated to the current view of the graph.

## Error categories worth exposing separately

A professional host application should distinguish at least these failure classes.

### Parser unavailable

The requested file syntax has no registered parser.

### Parse error

The concrete syntax cannot be converted into a valid AST.

### Component unavailable

The AST requests a runtime class that is not registered because a plugin is missing or was not loaded.

### Value restoration error

An attribute cannot be interpreted by the runtime data type.

### Interface restoration error

A saved proxy or multiplex export cannot be recreated in the current hierarchy.

### Connection restoration error

Both endpoints may exist, but the saved path, direction, or type is no longer valid.

### Initialization/runtime error

The scene was structurally restored, but a component reports an application-level problem during initialization or execution.

Keeping those stages separate makes support and automated testing much easier.

## Validation before replacing the active scene

For applications where a bad scene could interrupt hardware control, simulation, or a live demonstration, consider reconstructing and validating the new model before destroying the current one.

The exact isolation mechanism depends on the host, but the general principle is useful: parsing success alone is not proof that the runtime graph is executable.

## Headless and automated use

Assist AST is not tied to a graphical editor. The same pipeline can support:

- command-line scene conversion;
- regression tests that load and validate fixtures;
- generated workflows;
- CI checks for broken persistent paths;
- migration tools between scene versions;
- documentation/example validation;
- automated agents that modify a workflow structurally.

This is one of the main benefits of keeping the persistence model independent from UI code.

## Checklist for a host application

Before calling an AST integration complete, verify that the host can:

- enumerate available parsers dynamically;
- report a missing parser without modifying the current scene;
- load all required component plugins before reconstruction;
- preserve per-connection diagnostic messages;
- distinguish parse, reconstruction, and initialization failures;
- choose intentionally between full and incremental saving;
- set the workflow/scene path consistently for relative resources;
- warn when unknown or raw sections are only being preserved rather than interpreted;
- avoid silently dropping unresolved nodes or connections.

A loader that simply returns `true` or `false` throws away much of the information the AST architecture was designed to provide.
