# Runtime services and built-in components

Beyond the graph model, Assist Core contains a small set of services and ready-to-use components. They solve the recurring problems of driving a workflow, discovering plugins, adapting types, locating files, and observing performance.

## Scheduling a workflow

### The central scheduler

`helper::Scheduler` is the cooperative execution loop used by the core. Components register a function with a name and an optional desired interval. On every scheduler step, functions with no interval run immediately; periodic functions run once their requested delay has elapsed.

The scheduler also records useful operational information for each registered function:

- the elapsed time since its previous execution;
- the requested interval;
- whether it is paused;
- its recent execution count and measured frequency.

The loop can be advanced one step at a time or started continuously. Work can also be queued for a later scheduler cycle, optionally with a completion callback. Despite the internal name “async,” this deferred work is executed by the scheduler loop; it is not automatically moved to a worker thread.

Pausing is cooperative as well. A running process can yield to a nested scheduler loop and later be resumed. Cleanup callbacks provide a final hook when the main loop stops.

This design favors understandable ordering and integration with an interactive application. It should not be confused with an operating-system real-time scheduler or a general-purpose thread pool.

### `RTScheduler`

`RTScheduler` turns the central scheduling service into a graph component. Its configurable interval is expressed in milliseconds, and each execution emits an `RTEvent` containing the measured elapsed time. Other nodes can connect their task inputs to this signal to form a periodic workflow.

The name expresses the intended use in responsive simulation and control graphs, but timing remains subject to the host operating system and the amount of work performed during each scheduler cycle. It does not by itself provide hard real-time guarantees.

### `FrequencySignal`

`FrequencySignal` listens to any incoming signal and measures the time between consecutive events. It publishes those measurements into `VectorGraph` data, making it useful for dashboards, profiling views, and detecting an unexpectedly slow or irregular pipeline.

### Signal sequencers

`SignalSequencer` and `AnySignalSequencer` distribute one incoming event through a configurable number of outputs. Their outputs are notified in order. This is useful when several stages must be triggered from the same source while keeping the execution sequence visible in the graph.

## Type adaptation

### `TypeConv` and `TypeConvFactory`

Assist normally accepts a data connection only when its types are compatible. `TypeConv` makes supported exceptions explicit: it connects a source and destination through a conversion registered in `TypeConvFactory`, then performs the conversion when its task is triggered or its input changes.

Conversions are contributed through registration, so plugins can teach Assist how their own types interoperate. The core includes conversions between one rigid transform and a vector containing a rigid transform. If no suitable registration exists, the connection is rejected rather than attempting a lossy or surprising conversion.

This makes `TypeConv` preferable to hidden coercion: users can see where data changes representation, and a restored graph can validate that the required conversion plugin is present.

### ABI-aware casts

`helper::AbiCast` supports the factory and conversion systems when the runtime type is known only through `std::type_info`. It can test inheritance-compatible casts and recover the correct pointer across registered polymorphic types.

This is infrastructure rather than a graph component. Application authors should use normal C++ casts when static types are available and rely on `TypeConv` for user-visible data conversion. The current implementation uses the GNU C++ ABI (`cxxabi`), so it is also a portability boundary to consider when bringing Assist Core to another compiler family.

## Plugin discovery and loading

`helper::PluginRepository` connects the generated CMake layout to the running application. It tracks loaded internal and system libraries, identifies Assist plugins, loads a requested plugin, and processes the generated `_autoload` metadata after prerequisite libraries become available.

Loading a plugin makes its static registrations available—for example component types, conversions, AST bindings, or parsers. This is why copying a plugin library is not enough: it must also be discoverable in the expected runtime layout and loaded before its registered capabilities are requested.

The current runtime discovery uses GNU/Linux facilities such as `dlopen` and loaded-program-header inspection. Cross-platform applications should treat the plugin repository as a platform integration point.

## Files and workflow-relative paths

`helper::FileRepository` centralizes common path operations and remembers the current scene path. It can resolve an existing absolute path, look beside the current scene, and—on Linux—look beside the executable. It can also convert resources back to paths relative to the scene.

Scene-relative paths are important for portable projects. When a workflow and its assets move together, saved documents do not need to retain machine-specific absolute directories. Applications should set the scene path when opening a workflow and prefer relative references for assets that belong to that workflow.

## Timing and diagnostics

### `AdvancedTimer`

`helper::AdvancedTimer` is an opt-in profiling recorder. It captures named, nested time spans and numeric values per thread. Double-buffered records allow a monitoring tool to inspect one period while another is being collected.

The central scheduler uses it around periodic callbacks, and other modules can add their own measurements. Because recording is globally and individually activatable, normal runs need not collect profiling data continuously.

### Names and stack traces

`helper::NameDecoder` converts C++ runtime type information into class, template, and namespace names. Factories use these identities to describe and recreate registered components without requiring every type to repeat that metadata manually.

`helper::BackTrace` provides stack collection and signal descriptions for diagnostics. It helps framework and plugin developers explain invalid casts or unexpected states; it is not a substitute for presenting friendly validation errors to workflow users.

## Factories and the component catalogue

`ObjectFactory` is the catalogue behind component discovery. Plugins register task nodes, data nodes, and blocks with descriptions. Tools can enumerate those entries and create a selected type from its class, template, and namespace identity.

`TreeFactory` generalizes the same idea for operations over type hierarchies. Assist AST uses it to register save, load, path lookup, and connection handlers. A handler registered for a relevant base type can be selected and cached for a derived runtime type.

Together these factories keep the core open-ended: new domain components and new persistence behavior can arrive with a plugin instead of requiring a central list in the application.

## Built-in data vocabulary

Assist Core registers a practical baseline of data types, including scalars, strings, vectors, matrices, quaternions, rigid transforms, arrays, filenames, text files, and graphable numeric series. These types give plugins a shared vocabulary for common mathematical, geometric, and file-oriented data.

They are not intended to cover every domain. A plugin can register richer data types while still participating in the same parameter, connection, factory, and persistence systems.

