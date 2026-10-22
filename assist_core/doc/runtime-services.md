# Runtime services and built-in components

Assist Core contains a deliberately small set of general runtime services and utility components. They provide the infrastructure needed by many plugins without turning the core into a domain-specific application.

The most important services concern scheduling, component discovery, plugin loading, type adaptation, file resolution, profiling, and diagnostics.

## Scheduling a workflow

### `helper::Scheduler`

`helper::Scheduler` is the cooperative execution loop used by the core. Clients register named functions with an optional requested interval.

On each scheduler step:

- functions without a positive interval can run immediately;
- periodic functions are considered when their requested delay has elapsed;
- timing statistics are updated;
- queued deferred work can be executed by the scheduler loop.

For each registered function, the scheduler maintains useful operational state such as the requested interval, elapsed time, pause state, execution count, and measured recent frequency.

The scheduler can be advanced one step at a time or run continuously. This makes it suitable for integration into an interactive application whose main loop also processes windows, devices, or other framework events.

### Cooperative, not hard real time

The scheduler provides deterministic application structure, but it is not an operating-system hard real-time scheduler. Timing depends on:

- the host operating system;
- the duration of other registered functions;
- work performed in the same thread;
- external library behavior;
- device and driver latency.

A component named `RTScheduler` should therefore be interpreted as a convenient periodic graph source for responsive simulation/control pipelines, not as a hard-real-time guarantee.

### Deferred work

The scheduler can queue work for a later scheduler cycle, optionally with a completion callback. The internal API uses asynchronous terminology in places, but deferred work is not automatically dispatched to a worker thread.

Plugins that need true parallel execution should introduce a deliberate threading model and synchronize it with Assist rather than assuming the central scheduler is a thread pool.

### Cooperative pause/resume

The scheduler also supports cooperative pausing through a nested loop. This is useful for interactive tools that need to suspend normal processing while still servicing selected runtime actions.

## `RTScheduler`: periodic events in the graph

`RTScheduler` exposes the central scheduling service as an Assist component. Its interval parameter is expressed in milliseconds. Each execution emits an `RTEvent` containing the measured elapsed time.

A typical graph pattern is:

```text
[RTScheduler] -- RTEvent --> [Acquire]
                           --> [Simulation]
                           --> [Monitor]
```

Whether those consumers should all listen directly or be sequenced explicitly depends on the desired execution semantics.

## Signal sequencing

### `SignalSequencer`

`SignalSequencer<T>` receives a typed event and forwards it through a configurable sequence of outputs.

It is useful when several stages are triggered by one source but their ordering should be visible:

```text
                  +--> stage 1
[tick] -> sequencer --> stage 2
                  +--> stage 3
```

### `AnySignalSequencer`

`AnySignalSequencer` provides the same idea when the incoming signal type itself is not relevant to the sequencing logic.

Use sequencers when order is part of the workflow contract. If tasks are independent, separate subscriptions may be simpler and less coupled.

## `FrequencySignal`: observing event cadence

`FrequencySignal` listens to incoming events and measures the elapsed time between consecutive notifications. Measurements are published in `VectorGraph` data for monitoring and plotting.

Typical uses include:

- verifying the actual cadence of a device stream;
- checking whether a processing stage is keeping up;
- displaying measured loop frequency in a dashboard;
- detecting irregular triggering.

The component measures observed events; it does not control their rate.

## Type adaptation

### Why Assist does not silently convert everything

Typed graph connections are useful because they fail early when two components disagree about a representation. Automatically coercing values would make graphs easier to connect but harder to reason about and restore reliably.

Assist therefore keeps direct type compatibility strict and provides explicit conversion infrastructure for intentional adaptations.

### `TypeConvFactory`

`TypeConvFactory` is a registry of supported conversions. Plugins can add conversions for their own data models.

A registered conversion becomes part of the runtime vocabulary rather than a private cast hidden inside a consumer.

### `TypeConv`

`TypeConv` is the graph component that applies a registered conversion. It reacts to source data changes and propagates the converted representation when its requirements are valid.

The graph documents the transformation:

```text
Rigid transform --> [TypeConv] --> vector of rigid transforms
```

The core includes selected baseline conversions; additional domain conversions should normally live with the plugin that defines the relevant types.

### ABI-aware runtime casts

`helper::AbiCast` supports parts of the generic factory and data system where only `std::type_info` is known at runtime. It can resolve inheritance-compatible pointer adjustments for registered polymorphic types.

This is infrastructure for generic runtime behavior. Component code should still use ordinary C++ typing whenever static types are available.

The current implementation relies on GNU C++ ABI facilities (`cxxabi`), making this area a portability boundary for non-GNU-compatible compiler ecosystems.

## Component discovery

### `ObjectFactory`

`ObjectFactory` is the runtime catalogue used to discover and instantiate graph components. Registered entries describe constructible types and can create nodes or data from their runtime identity.

A graphical editor can therefore build a component browser from registrations rather than a hard-coded list.

A well-registered component should provide a useful human-readable description. The factory entry is often the first documentation an end user sees when choosing a component.

### `TreeFactory`

`TreeFactory` generalizes dispatch over a runtime type hierarchy. Instead of selecting behavior only by one exact C++ type, it can find an appropriate handler registered for a compatible class in the inheritance tree.

Assist AST uses this pattern for operations including:

- saving runtime objects into AST elements;
- loading AST elements back into runtime objects;
- resolving connectable paths;
- reconstructing saved connections.

This is an important extensibility mechanism: adding a new derived runtime type does not necessarily require modifying every generic subsystem.

## Plugin discovery and loading

### `helper::PluginRepository`

`PluginRepository` bridges the generated Assist build layout and the running application.

It can:

- inspect loaded libraries;
- distinguish Assist/internal and system libraries;
- discover plugin markers from the generated layout;
- load requested shared libraries;
- process generated autoload metadata after prerequisites are available.

Loading a plugin is significant because many Assist capabilities are installed through static registration performed when the shared library is loaded.

A plugin may register:

- components;
- data types;
- type conversions;
- AST bindings;
- parsers;
- other plugin-specific factories.

A library present on disk but never loaded has not necessarily contributed those registrations to the running process.

### Platform boundary

The current plugin repository uses GNU/Linux mechanisms such as `dlopen` and loaded-program-header inspection. Applications targeting another platform should consider plugin loading a platform adaptation layer rather than assuming the existing implementation is portable unchanged.

## Workflow-relative files

### `helper::FileRepository`

`FileRepository` centralizes common resource lookup rules and stores the current scene path.

It can resolve paths from several useful locations, including:

- an already valid absolute path;
- the directory of the current scene;
- on Linux, locations relative to the executable.

It can also convert a resolved path back to a scene-relative form.

### Why relative resources matter

Portable Assist projects should avoid embedding workstation-specific absolute directories when an asset belongs to the workflow.

For example:

```text
project/
├── scene.assist
├── meshes/
│   └── liver.obj
└── data/
    └── calibration.txt
```

If the scene stores `meshes/liver.obj`, the project can move as a unit between development machines, CI, demonstrations, and packaged applications.

Hosts should set the current scene path consistently when opening or saving a workflow.

## Profiling and timing

### `helper::AdvancedTimer`

`AdvancedTimer` is an opt-in profiling recorder. It supports named nested time regions and numeric values, grouped per thread.

Its double-buffered record model lets one set of timing data be inspected while a new period is being recorded.

The central scheduler already uses this infrastructure for selected measurements, and plugins can contribute their own sections.

For a per-step tree in the terminal, configure a one-call capture on the step
timer and enable printing for the simulation thread. `SofaRoot` uses `Sofa` as
its step timer and replays SOFA's nested timer records into the same capture:

```cpp
using Timer = assist::core::helper::AdvancedTimer;
auto config = Timer::getCaptureConfig(std::this_thread::get_id());
config.scope = Timer::CaptureScope::TimerSubtree;
config.scope_timer = "Sofa";
config.window = Timer::WindowMode::TriggerCalls;
config.trigger_timer = "Sofa";
config.trigger_calls = 1;
config.keep_timeline = true;
Timer::configureCapture(std::this_thread::get_id(), config);
Timer::setStepPrintLevel(std::this_thread::get_id(), 1, 1.0);
Timer::activateTimer();
```

Printing level `0` is the default and produces no output. Level `1` prints at
most once per interval (one second above); level `2` prints every completed
step. Each line shows a measured timer's inclusive and self time in
milliseconds. `@` lines show sampled values. The tree is built from the
profiler's immutable timeline when the step ends, so delayed SOFA records and
native ASSIST timers share the same timestamp-based hierarchy.

Use `AdvancedTimer` for performance introspection, not for application semantics. A workflow should remain correct when profiling is disabled.

## Logs and diagnostics

### Node-local logs

Every `BaseNode` provides local informational and error streams. Messages are retained by the node and can optionally also be printed to the terminal through the `printLog` parameter.

This gives generic UIs a common place to show component diagnostics without intercepting arbitrary `stdout` from every plugin.

Use node logs for recoverable runtime information meaningful to the workflow author. Use exceptions, assertions, or lower-level diagnostics for programmer errors according to the needs of the plugin.

### `helper::NameDecoder`

`NameDecoder` turns C++ runtime type information into class, template, and namespace names. These identities support factory registration and generic component descriptions.

This reduces repetitive manual metadata while still allowing the runtime to recreate or display a component by its type identity.

### `helper::BackTrace`

`BackTrace` collects stack information and signal descriptions for debugging framework-level failures.

It is primarily a developer diagnostic facility. End-user errors such as a rejected connection or missing parser should still be reported through precise validation messages instead of requiring a stack trace to understand the problem.

## Built-in data vocabulary

Assist Core registers a baseline set of commonly useful data types, including scalar values, strings, vectors, matrices, quaternions, rigid transforms, arrays, file-oriented types, and numeric graph/history containers.

This vocabulary exists to make independent plugins interoperable for common concepts. It is not intended to replace domain-specific models.

When introducing a new type, consider whether it is:

- generic enough to belong in the shared core vocabulary; or
- specific to one integration and therefore better registered by that plugin.

Keeping the core vocabulary focused reduces unnecessary coupling between otherwise independent domains.

## How the runtime services fit together

A typical Assist startup and execution sequence looks like this:

```text
CMake-generated runtime layout
            |
            v
    PluginRepository
            |
            +--> load plugin libraries
                    |
                    +--> ObjectFactory registrations
                    +--> TypeConv registrations
                    +--> AST/parser registrations

workflow creation/loading
            |
            v
      live Assist graph
            |
            +--> Scheduler / signals drive tasks
            +--> FileRepository resolves assets
            +--> node logs expose diagnostics
            +--> AdvancedTimer records performance
```

These services are intentionally orthogonal. A plugin can use only the pieces it needs while still participating in the same runtime model.
