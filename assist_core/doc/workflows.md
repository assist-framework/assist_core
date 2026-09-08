# Working with an Assist graph

Assist workflows are normally manipulated through an application or graphical editor. The precise interface depends on the surrounding Assist modules, but the underlying experience follows the same pattern.

## 1. Choose components

Plugins publish the nodes and data types available to the application. Users select components by their role rather than by the library that implements them: a scheduler, a device source, a transform, a visualizer, or a simulation step.

Each component has a name, description, parameters, and a set of possible connections. Names are significant because they make nodes addressable within a hierarchical graph and allow saved connections to be restored.

## 2. Configure state

Parameters expose the choices intended for configuration. They may be simple values such as a period or an output count, or richer mathematical and file-oriented types. Changes are observable, so a component can adapt without requiring the entire graph to be rebuilt.

Start from defaults and override only values that express application intent. Assist's persistence layer can then produce compact documents containing the meaningful differences.

## 3. Connect data flow

Connect outputs to compatible inputs to describe where values come from and where they go. Type checks protect the graph from accidental mismatches. If a registered conversion exists, the `TypeConv` component can make that adaptation an explicit part of the workflow.

List links and in/out links cover cases where a component consumes several sources or shares mutable data, but the same principle applies: connections should make dependencies visible.

## 4. Connect execution flow

Signals trigger task inputs. This is the control plane of the graph and can be designed independently from its data topology.

The core includes examples of common timing patterns:

- `RTScheduler` emits periodic events based on a requested interval;
- `SignalSequencer` fans an event out through an ordered set of outputs;
- `FrequencySignal` measures time between received events for monitoring.

These components are useful building blocks, not a guarantee of hard real-time execution. End-to-end timing still depends on the host operating system, connected work, and application-level scheduling.

For a broader tour of the central scheduler, conversion system, plugin loader, file handling, and profiling support, see [Runtime services and built-in components](runtime-services.md).

## 5. Structure the workflow

As a graph grows, move related nodes into groups. Once a subgraph represents a stable reusable operation, present it as a block and expose only the input, output, parameter, and signal connections that callers need.

Good blocks have a small interface and a clear purpose. Their internal nodes remain inspectable, but users do not need to understand that internal wiring to reuse the block.

## 6. Initialize and run

Assist initializes nodes after the scene has been assembled. Schedulers and incoming signals then drive tasks, while data modifications propagate through the connections and policies configured by the graph.

Nodes collect their own informational and error messages. Applications can display these logs centrally or print them to the terminal when the node's logging option is enabled.

## 7. Save and evolve

With Assist AST and a registered parser, the graph can be represented as a document, restored later, compared with another graph, or saved incrementally. See [Assist AST](../../assist_ast/README.md) for the persistence philosophy.

When evolving a workflow, prefer stable node names and explicit public block interfaces. These make saved paths understandable and reduce coupling between external files and internal graph layout.
