# Assist AST

Assist AST is the persistence, interchange, and tooling layer for Assist workflows. It translates between the live C++ objects managed by Assist Core and a format-neutral tree containing the structure that should survive outside the running process.

The central idea is simple: **a live graph is not a file format**.

A running Assist application contains pointers, callbacks, registered C++ types, transient scheduler state, and plugin-owned objects. Those details are necessary for execution but are not a stable representation of user intent. Assist AST extracts the durable part of the workflow so it can be written, reloaded, compared, merged, generated, or inspected by tools.

## What the AST represents

The model can describe:

- nodes and their runtime class identity;
- hierarchical sections and nested graph structure;
- named attributes and parameter values;
- data and signal connections expressed as paths;
- input/output proxy exports across group or block boundaries;
- multiplexed interfaces;
- internal data used by registered persistence handlers;
- comments, new lines, and parser-specific/raw sections when a syntax chooses to preserve them;
- merge state indicating whether elements were created, restored, merged, or modified.

The AST is therefore richer than a list of nodes and edges. It is designed to preserve enough intent for an editor or loader to reconstruct the same public workflow structure.

## Why a separate persistence model?

Separating persistence from the runtime provides several advantages.

### File formats stay independent from execution

A parser only needs to translate between a syntax and the AST. It does not need to know how every component executes or how every runtime connection is installed.

### Runtime classes stay independent from one syntax

Assist Core does not need XML-, JSON-, YAML-, or DSL-specific logic in every node. A new syntax can be added without changing the runtime model.

### Tools can work on workflows without executing them

A converter, editor, diff tool, generator, or validator can manipulate the AST representation without becoming the owner of the runtime scheduling model.

### Incremental workflows become possible

Because the AST tracks restored and modified elements, an application can distinguish loaded intent from newly generated state and can preserve selected parts of a document while the live graph evolves.

## Architecture

At a high level, Assist AST sits between three systems:

```text
             concrete syntax
          XML / DSL / other parser
                   |
                   v
            +--------------+
            |  Assist AST  |
            +--------------+
             /            \
            v              v
  persistence bindings   tooling
            |           diff/merge/UI
            v
       Assist Core
       live graph
```

The parser understands syntax. The binding layer understands how runtime object categories map to AST elements. The AST itself carries the format-independent structure between them.

## AST elements

The current model contains several important element families.

### `AstRootElement`

The root owns top-level sections and coordinates deferred connection loading.

### `AstSectionElement`

A section groups child AST elements. It can also retain parser selection and raw source text when a format needs to preserve a section that is not interpreted directly by the generic model.

### `AstNodeElement`

A node element records the component class and contains attributes and nested sections associated with that node.

### `AstAttribute`

An attribute can hold several kinds of persistent intent:

- a literal value;
- one or more connection paths;
- an input or output proxy export name;
- an input or output multiplex export name.

This mirrors an important Assist concept: the same runtime endpoint may participate both in configuration and in graph/interface structure.

### Auxiliary elements

Comment, newline, and internal-data elements let parsers and bindings preserve additional document information without forcing it into the basic node/attribute model.

## Connections use paths, not addresses

A runtime connection is between C++ objects. A persistent connection cannot rely on those addresses because they change on every process execution.

Assist AST therefore stores a connection using an `AstConnectionPath`:

```text
[node path | attribute]
```

The node path identifies the owner in the graph hierarchy; the attribute identifies the endpoint on that owner.

This is why stable node names and stable public block interfaces matter for long-lived workflows.

## Deferred connection restoration

A document may mention a connection before the destination node or plugin-owned endpoint has been fully reconstructed. Assist AST does not require parsers to solve this ordering problem themselves.

Loading is deliberately staged:

1. parse the document;
2. create/bind the required runtime structure;
3. configure values and interfaces;
4. collect connection objects;
5. resolve connections after the relevant endpoints exist.

Each deferred connection tracks whether loading succeeded and retains diagnostic text when it did not.

## Save policy

Assist AST can avoid producing scene files dominated by default values. `AstSaveStatus` distinguishes modes such as:

- normal saving of modified non-default values;
- force-save;
- force-no-save;
- preservation of the raw loaded value.

The purpose is not to minimize file size at all costs. It is to keep the document focused on choices that belong to the workflow while still allowing a host application to force explicit values when reproducibility requires it.

## Incremental representation

AST elements carry state such as `AST_CREATED`, `AST_RESTORED`, `AST_MERGED`, and `AST_MODIFIED`. The parser registry also exposes an increment operation between a previously loaded root and a newly generated root.

This supports editors in which the current runtime graph has evolved from an existing document. Instead of treating every save as a completely unrelated rewrite, tools can preserve loaded structure and reason about the difference.

The exact conflict policy and user interaction remain responsibilities of the host application.

## Parser registry

`AstParserRegistry` registers parsers by name and extension. A host can:

- request a parser explicitly by name;
- select one from a filename extension;
- list the registered parser names;
- connect application-level load/save actions to the registry.

Concrete parsers are supplied by other Assist modules. Do not assume that every Assist deployment supports the same file extensions.

## Runtime bindings

The `binding/` layer registers operations for common Assist Core categories such as nodes, data nodes, parameters, local tasks, contexts, groups, blocks, internal data, and connectables.

Those handlers are selected through the core `TreeFactory` mechanism. This allows persistence behavior to follow the runtime type hierarchy instead of centralizing all cases in one serializer.

Plugins can therefore extend the persistence model alongside the runtime types they introduce.

## Documentation

- [Persistence model](doc/persistence.md) explains AST structure, save modes, connection paths, merge state, and deferred restoration in detail.
- [Using Assist AST in an application](doc/workflows.md) describes loading, saving, parser discovery, diagnostics, and incremental workflows.
- [Assist Core](../assist_core/README.md) introduces the live graph represented by the AST.

## What Assist AST does not decide

Assist AST deliberately does not define:

- the one official scene syntax;
- how a GUI presents conflicts;
- which plugins a host is allowed to load;
- where files are stored;
- whether opening a scene replaces or merges the current runtime graph;
- whether unknown parser-specific sections should be editable or only preserved.

Those are application-level decisions. Keeping them outside the AST allows the same persistence layer to serve a desktop editor, a headless runner, a conversion tool, a test system, or a generated workflow pipeline.
