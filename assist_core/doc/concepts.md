# Core concepts

Assist uses a small set of concepts to describe workflows. Understanding their roles is more important than knowing the underlying C++ classes.

## The graph is the application

An Assist application is a graph of nodes. Each node has a unique name within its context and represents one responsibility: producing data, transforming it, reacting to an event, controlling a device, or grouping other nodes.

The graph is both executable and inspectable. Tools can enumerate its components, show their descriptions, expose editable parameters, inspect connections, and collect logs without needing custom support for every component.

## State and execution are separate

Assist distinguishes between two questions:

1. **What data is available?** Parameters and typed data links answer this question.
2. **When should work happen?** Signals, task inputs, and schedulers answer this question.

This distinction prevents timing behavior from being hidden inside data access. A value may change without forcing every possible consumer to run immediately, while a signal can deliberately trigger one or more tasks. Components can still react to data modifications when that is the desired policy.

## Parameters are observable configuration

Parameters are named, typed values owned by nodes. They carry descriptions, support change callbacks, track modifications, and can participate in connections. In practice, they form the boundary between a component's implementation and the tools or people configuring it.

Defaults matter. They make a newly created component useful and allow persistence tools to avoid writing unchanged values. This supports concise workflow files and makes user choices stand out from framework defaults.

## Connections are typed contracts

Data inputs and outputs declare the kind of value they accept. A connection is valid only when the endpoints are compatible. When direct compatibility is not available, registered conversion components can adapt supported types explicitly.

Signals form a parallel connection system for events. A signal carries an event type—or acts as a generic notification—and can fan out to multiple task inputs. Keeping these connections visible makes ordering and triggering easier to reason about.

## Groups organize; blocks encapsulate

Both groups and blocks contain child nodes, but they express different intentions:

- A **group** is primarily an organizational subgraph. It may expose connections dynamically, which is useful while constructing or editing a workflow.
- A **block** is a reusable composition with a controlled interface. Selected internal ports are exposed as proxies, so users can work with the block without depending on its internal layout.

Multiplexed interfaces can gather several internal ports behind one external access point. This lets a complex assembly present an interface shaped for its users rather than mirroring every internal connection.

## Components describe themselves

Factories register available node and data types together with human-readable descriptions. This enables editors and other tools to present a catalogue of components and instantiate them by class, template, and namespace identity.

The resulting model is plugin-friendly: Assist Core defines the contracts, while optional modules contribute the vocabulary needed for a particular domain.

## Lifecycle and ownership

A graph is constructed first, connected second, and initialized after the complete structure is available. Contexts own their child nodes and enforce naming within a hierarchy. Connections also observe endpoint destruction so a changing graph can disconnect safely.

The practical consequence is that components should treat initialization as the point where the surrounding workflow is ready—not as the moment their C++ object was allocated.

