# Using Assist AST in an application

Assist AST normally sits between an Assist-facing user interface and the live Assist Core graph. Most users interact with it indirectly when opening, saving, importing, or updating a workflow.

## Loading a workflow

A typical load operation has four conceptual stages:

1. Select a registered parser from the requested format or filename extension.
2. Read the document into AST elements.
3. Create and configure runtime nodes through the registered Assist factories.
4. Resolve saved connection paths after the required nodes and endpoints exist.

Loading depends on the component plugins used by the document. If a component type or parser is not registered in the running application, the AST cannot invent it; the application should preserve and present the resulting diagnostic clearly.

## Saving a workflow

Saving performs the reverse mapping. Registered handlers visit runtime objects, create AST nodes and attributes, translate live connections into stable paths, and pass the resulting tree to a parser.

Applications can choose whether to write a complete description or an incremental model relative to previously loaded content. The default-oriented save policy is useful for human-maintained workflows because it emphasizes deliberate configuration rather than repeating every built-in value.

## Parser discovery

Parsers advertise a name and extension through the registry. Applications can list registered parsers for a format chooser, request one explicitly by name, or infer one from a filename.

Because concrete parsers are supplied elsewhere in the Assist ecosystem, do not assume that every deployment supports the same extensions. Query the registry and make unavailable formats visible to the user before starting an operation.

## Designing workflows that persist well

- Give nodes stable, meaningful names; connection paths depend on them.
- Treat block interfaces as public contracts and avoid exposing unnecessary internal ports.
- Prefer explicit type conversions so restored graphs have the same data-flow semantics.
- Preserve diagnostics from unresolved connections rather than silently dropping them.
- Register component, AST binding, and parser plugins before attempting to load a document.

## Integration boundary

Assist AST provides representation, binding factories, merge state, and parser registration. A host application still decides where files come from, how errors are shown, when a graph replaces the current one, and which plugins are trusted and loaded.

This boundary is intentional. It lets the same workflow model serve a desktop editor, a command-line conversion tool, an embedded application, or an automated pipeline without forcing them to share the same user experience.

