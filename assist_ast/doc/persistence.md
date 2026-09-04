# Persistence model

Assist AST represents the intent of a workflow rather than taking a raw snapshot of process memory. It is a bridge between a durable document and the live objects managed by Assist Core.

## A structural description

The AST is a hierarchy rooted in an Assist model. Containers hold child nodes and attributes describe configurable values and connectable endpoints. During loading or saving, AST elements can be bound to their corresponding runtime objects.

Connections use two-part paths: a node path identifies the owner and an attribute name identifies the endpoint. This keeps documents readable and restorable across process executions, where C++ addresses necessarily change.

The same attribute can describe more than a literal value. It may also carry connection paths or record that an internal endpoint is exposed through a block proxy or multiplexed interface.

## Meaningful values, not noise

The save policy distinguishes several cases:

- normal saving keeps modified, non-default values;
- force-save preserves a value regardless of modification state;
- no-save deliberately omits it;
- loaded values can be retained as they appeared in the source document.

This allows applications to keep workflow files compact without losing values that must remain explicit. It also separates a component's defaults from the decisions made by the workflow author.

## Incremental evolution

AST elements track whether they were created, restored, merged, or modified. The root model can be incremented against a previously loaded model, and save options can retain both model and view information.

This supports an important Assist use case: evolve a workflow without rewriting every element as if it were new. Tools can preserve loaded intent, add new structure, and identify differences. Exact conflict presentation and user interaction remain the responsibility of the application using the AST.

## Deferred connections

Nodes and attributes must exist before all paths can be resolved. Assist AST therefore collects connection objects and loads them after the relevant structure has been created. Each connection reports whether it loaded successfully and retains diagnostic text when resolution fails.

This two-stage approach makes document order less important and provides applications with actionable errors for missing nodes, renamed attributes, incompatible ports, or unavailable component types.

## Format independence

The AST describes semantics; a parser describes syntax. Keeping them separate means a new file format does not need to reimplement graph construction, connection resolution, or save policy. Likewise, the runtime is not coupled to a particular document technology.

