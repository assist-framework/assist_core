# Assist AST

Assist AST is the persistence and interchange layer for Assist workflows. It translates between a live Assist Core graph and a format-neutral tree containing nodes, attributes, hierarchy, and connection paths.

The library deliberately does not define one mandatory file syntax. Parsers register by name and file extension, allowing XML, JSON, or another representation to be provided by separate modules while sharing the same in-memory model.

## Why a separate AST?

A running graph contains C++ objects, pointers, callbacks, and runtime state. Those details are not suitable as a durable document. The AST captures user-relevant structure instead:

- the kinds and names of nodes;
- nested containers;
- parameter values that should be preserved;
- connections expressed as paths rather than memory addresses;
- exported proxy and multiplex interfaces;
- status information used when merging or updating a model.

This separation lets editors and serializers work with workflows without becoming responsible for their execution.

## Documentation

- [Persistence model](doc/persistence.md) explains what the AST represents and how changes are handled.
- [Using AST in an Assist application](doc/workflows.md) outlines loading, saving, parsers, and integration expectations.
- [Assist Core](../assist_core/README.md) introduces the live runtime graph represented by the AST.

## Relationship to parsers

Assist AST provides the parser interface and registry, but concrete syntax support is plugin-defined. An application can select a parser by its registered name, extension, or filename. The parsers available to an end user therefore depend on the modules included and loaded by that Assist distribution.

