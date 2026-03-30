\page assist_core_index assist_core Documentation

# assist_core Documentation

This documentation covers the internal workings of the **assist_core** plugin, the core of the Assist software suite.

## Documentation Pages

### Global Architecture
- **\subpage assist_core_architecture** - Overall architecture, fundamental concepts, code organization

### Build System
- **\subpage assist_core_cmake** - CMake build system, two-phase mechanism, plugin autoload, dependency resolution

### Core Mechanisms

#### Factory and Object Creation
- **\subpage assist_core_factory** - Factory system for dynamic node creation, type introspection

#### Inter-Node Communication
- **\subpage assist_core_signals** - Signal/event system, task orchestration
- **\subpage assist_core_data_links** - Data flow between nodes, typed links

#### Data Types
- **\subpage assist_core_types** - Geometric types (Vec, Mat, Quat), rigid transformations

## Components Overview

```
assist_core/
├── Architecture
│   ├── Node model (BaseNode, TaskNode, DataNode)
│   ├── Global context (Context)
│   └── Memory management (Allocator)
│
├── Communication
│   ├── Signals (Signal<EV>, SignalOut<EV>)
│   ├── Data Links (DataLinkIn, DataLinkOut, DataLinkInOut)
│   └── Tasks (LocalTask, TaskInput, TaskRequirement)
│
├── Dynamic Creation
│   ├── ObjectFactory (node creation by name)
│   ├── TreeFactory (type-based dispatch)
│   └── ClassEntry (class metadata)
│
└── Types
    ├── Vectors (Vec<N,T>)
    ├── Matrices (Mat<M,N,T>)
    ├── Quaternions (Quat<T>)
    └── Transformations (Rigid, RigidDeriv)
```

## Key Concepts

### Dataflow Graphical Programming

Assist uses a **dataflow programming** model where:
- **Nodes** represent operations or data
- **Links** connect outputs to inputs
- **Signals** orchestrate execution

### Type Safety

The entire system is **strongly typed**:
- Data Links are templated by type (`DataLinkIn<Vec3>`)
- Signals carry the event type (`Signal<MyEvent>`)
- Conversions are checked at connection time

### Performance

Key optimizations:
- No dynamic allocation in hot paths
- Cache-friendly (contiguous data)
- SIMD vectorization (SSE/AVX)
- Polymorphic dispatch without vtable (TreeFactory)

## Getting Started

1. Read **\subpage assist_core_architecture** to understand the concepts
2. Check **\subpage assist_core_cmake** to build
3. Study **\subpage assist_core_factory** to create your own nodes
4. Explore **\subpage assist_core_signals** and **\subpage assist_core_data_links** for communication

## Quick Example

```cpp
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/tasks/LocalTask.h>
#include <assist/core/type/Vec.h>

class MyNode : public assist::core::TaskNode {
public:
    // Data inputs
    assist::core::DataLinkIn<assist::core::Vec3> d_input;
    // Data outputs
    assist::core::DataLinkOut<assist::core::Vec3> d_output;
    // Notification signal
    assist::core::SignalOut<assist::core::TaskEvent> d_signal;

    MyNode()
        : d_input(_init("input", "Input", this))
        , d_output(_init("output", "Output", this))
        , d_signal(_init("signal", "Signal", this))
    {}

    void finalize() override {
        TaskNode::finalize();
        new MyTask(this);
    }

    class MyTask : public assist::core::LocalTask {
        MyNode* m_node;
    public:
        MyTask(MyNode* n)
            : LocalTask(_init("task", "Task", n))
            , m_node(n)
        {
            // Trigger when input changes
            new assist::core::TaskInput_OnValue<assist::core::Vec3>(
                _init("onInput", "", this),
                &m_node->d_input,
                &MyTask::execute
            );
        }

        void execute(void*) {
            auto val = m_node->d_input.getValue();
            m_node->d_output.beginEdit() = val * 2.0;
            m_node->d_output.endEdit();
            m_node->d_signal.notify_event();
        }
    };

    // Factory registration
    static assist::core::ObjectFactory::RegisterObject registerObject() {
        return assist::core::ObjectFactory::RegisterObject()
            .add<MyNode>("My custom node");
    }
};
```

## Additional Resources

- Doxygen: Documentation generated from code comments
- Examples: `/assist/lib/assist_core/examples/` (if available)
- Tests: `/assist/lib/assist_core/tests/` (if available)
