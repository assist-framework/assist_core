\page assist_core_architecture assist_core Architecture

# assist_core - Architecture and Core Concepts

## Overview

**assist_core** is the foundational plugin of the Assist suite. It provides the infrastructure for creating graphical dataflow-based programming applications. This module defines the core mechanisms for:

- **Node** management (tasks and data)
- **Signal** system (event-driven programming)
- **Data connections** (links)
- **Factory** for object creation
- Memory management with **allocators**

## Code Organization

Source code is organized as follows:

```
assist_core/
├── src/assist/core/
│   ├── model/              # Data model core
│   │   ├── nodes/          # Node types (BaseNode, TaskNode, DataNode, etc.)
│   │   ├── links/          # Connection system (DataLinks, Signals, Params)
│   │   ├── tasks/          # Local task management
│   │   ├── Base.h          # Base classes (BaseConnectable, BaseLocalTask, etc.)
│   │   ├── BaseData.h      # Data management (ConnectableData, etc.)
│   │   ├── Allocator.h     # Memory allocation system
│   │   └── Context.h       # Application global context
│   ├── factory/            # Object creation factories
│   │   ├── TreeFactory.h   # Hierarchical type-based factory
│   │   ├── ObjectFactory.h # Main node factory
│   │   └── ClassEntry.h    # Factory class entries
│   ├── components/         # Base components
│   │   ├── RTScheduler.h   # Real-time scheduler
│   │   ├── TypeConv.h      # Type conversion
│   │   └── FrequencySignal.h # Frequency-based signals
│   ├── type/               # Geometric data types
│   │   ├── Vec.h, Mat.h    # Vectors and matrices
│   │   ├── Quat.h          # Quaternions
│   │   └── RigidTypes.h    # Rigid types
│   └── helper/             # Utilities
│       ├── Cast.h          # Dynamic casting system
│       ├── Scheduler.h     # Scheduling manager
│       └── NameDecoder.h   # Type name decoding
└── CMakeLists.txt          # Build configuration
```

## Core Concepts

### 1. The Node System

Assist uses a graphical programming model based on interconnected **nodes**. There are three main types:

#### BaseNode
Abstract base class for all nodes. Provides:
- A **unique name** within the context
- Log streams (`sout`, `serr`, `sendl`)
- Internal data (`internalData`)
- Lifecycle management (construction, finalization, destruction)

#### TaskNode
Node containing **executable tasks**. A TaskNode:
- Contains one or more local tasks (`LocalTask`)
- Has data inputs/outputs (DataOut, DataLink)
- Emits signals to orchestrate execution

#### DataNode<T>
Node containing a **typed value**. Used for:
- Storing data shared between nodes
- Propagating changes via signals
- Linking to other data

### 2. The Connection System (Connectables)

Nodes communicate through **Connectables**:

#### BaseConnectable
Common interface for all connectable elements:
- **DataLink**: Typed data connection (input/output)
- **Signal**: Event notification mechanism
- **Params**: Configurable parameters

#### ConnectableData<T>
Typed data manager with:
- **Local value**: Internal storage of type T
- **Link**: Pointer to external data source
- **Invalidation**: Change propagation mechanism

When linked data is modified, it notifies listeners via the `signal_modification` signal.

### 3. The Signal System

The signal system enables event-driven programming:

```cpp
template<class EV>
class Signal {
    void notify(EV* event);           // Notify all listeners
    void notify_event(Args... args);   // Create and emit event
};
```

- **EV**: Event type (must be constructible)
- **Strong typing**: Only tasks waiting for this event type can receive the notification

### 4. The Object Factory

#### ObjectFactory
Main factory for dynamic node creation:

```cpp
// Registering a new node type
static ObjectFactory::RegisterObject registerObject()
    .add<MyNode>("Node description");

// Dynamic creation
auto node = ObjectFactory::create(description);
```

The factory uses:
- **ClassEntry**: Meta-information about a class (name, type, description)
- **NodeClassEntry<T>**: Specialization for TaskNodes
- **DataClassEntry<T>**: Specialization for DataNodes

#### TreeFactory<Tag, Return, Args...>
Hierarchical factory for type-based function dispatch:
- Organizes handlers in a type tree
- Enables polymorphic calls without vtable
- Used for type conversions and visits

### 5. The Task System

#### BaseLocalTask
Executable task within a TaskNode. Characteristics:
- Belongs to a **TaskContainer** (the parent TaskNode)
- Has **inputs** (execution dependencies)
- Has **requirements** (execution conditions)
- Can emit **output signals**

#### TaskPolicy
Task validity manager:
- Checks that all **requirements** are satisfied
- Manages **installation** of inputs on links
- Triggers execution when conditions are met

### 6. Memory Management

#### Allocator
Memory management system with **sentinels**:
- Notifies listeners before destruction
- Enables automatic disconnections
- Used by all connectables

#### InternalDataContainer
Typed internal data storage per node:
- Fast access by type (`get<T>()`)
- Automatic cleanup on destruction

### 7. The Global Context

#### Context
Singleton containing all application nodes:
- Stores node `shared_ptr`s
- Provides **fast access** by type (TFastAccessor)
- Manages creation/deletion **notifications**
- Entry point for serialization

## Typical Execution Flow

1. **Creation**: `ObjectFactory::create()` → instantiation via ClassEntry
2. **Finalization**: `finalize()` → connection of internal tasks
3. **Initialization**: `init()` → post-construction configuration
4. **Execution**: Triggered signal → tasks executed according to dependencies
5. **Destruction**: Destructor → sentinel → notifications → cleanup

## Simple Node Example

```cpp
class MyNode : public TaskNode {
public:
    // Configurable parameters
    Params<double> d_value;

    // Input/output data
    DataLinkIn<Vec3> d_position;
    DataLinkOut<Vec3> d_result;

    // Notification signal
    SignalOut<MyEvent> d_signal;

    // Local task
    class MyTask : public LocalTask {
        void execute() { /* ... */ }
    };

    MyNode()
    : d_value(_init(1.0, "value", "Configuration value"))
    , d_position(_init("position", "Input position", this))
    , d_result(_init("result", "Output result", this))
    , d_signal(_init("signal", "End signal", this))
    {}
};
```

## Extension Points

The framework is extensible via:
- **Inheritance** from TaskNode, DataNode, LocalTask
- **Registration** in ObjectFactory for dynamic creation
- **Definition** of new event signal types
- **Specialization** of TreeFactory for custom dispatch
