\page assist_core_data_links Data Links and Data Flow

# Data Link System

## Overview

The **Data Link** system enables typed data connections between nodes. It is the foundation of **dataflow programming** in Assist: data flows from node to node via typed and secure links.

## Key Concepts

### Connectable

Common interface for all elements that can be connected:

```cpp
class BaseConnectable {
    virtual Iterable<BaseConnectable> connectedTo() const = 0;
    virtual bool isConnectedTo(const BaseConnectable* c) const;
    virtual bool canConnect(BaseConnectable* c) const = 0;
    virtual void connect(BaseConnectable* c) = 0;
    virtual void disconnect(BaseConnectable* c) = 0;
};
```

### DataLinkIn: Data Input

**Input** point to receive data from another node:

```cpp
template<class T>
class DataLinkIn : public BaseDataLinkIn {
    const T& getValue() const;           // Read access
    bool isValid() const;               // Validity check
    long getNbModification() const;       // Modification count
};
```

**Characteristics**:
- Single data source (1-to-1)
- Read-only (to modify, use `DataLinkInOut`)
- Automatic change propagation via signals

### DataLinkOut: Data Output

**Output** point to send data to other nodes:

```cpp
template<class T>
class DataLinkOut : public BaseDataLinkOut {
    T& beginEdit();            // Begin modification
    void endEdit();              // End and notify
    const T& getValue() const;  // Read access
};
```

**Lifecycle**:
1. `beginEdit()`: Get modifiable reference
2. Data modification
3. `endEdit()`: Notify listeners and increment modification counter

### DataLinkInOut: Input/Output

Combination of both: can receive AND send data:

```cpp
template<class T>
class DataLinkInOut : public BaseDataLinkInOut, public ConnectableData<T>;
```

**Typical usage**: Configurable parameters with default value that can be linked to an external source.

### DataListInput: Input List

To receive data from **multiple sources** (n-to-1):

```cpp
template<class T>
class DataListInput : public BaseDataListInput {
    unsigned size() const;                    // Number of connections
    const T& getValue(unsigned id) const;   // Access by index
};
```

## ConnectableData: Internal Mechanism

### Architecture

```cpp
template<class T>
class ConnectableData : public BaseDataSignal {
    T m_value;                // Local value (storage)
    BaseDataSignal* m_link;   // Pointer to source (if linked)
    int m_cast_offset;        // Offset for ABI cast
    bool m_link_valid;        // Link validity
};
```

### Operating Modes

#### Mode 1: Local Value (Autonomous)

```cpp
ConnectableData<Vec3> data;
data.beginEdit() = Vec3(1, 2, 3);
data.endEdit();

// m_link == nullptr
// m_value contains the value
```

#### Mode 2: Active Link (Forward)

```cpp
ConnectableData<Vec3> data;
data.connect(source);  // Link to a source

// m_link points to source
// getValue() redirects to source
```

#### Mode 3: Broken Link (Copy)

```cpp
data.disconnect(source);

// Source value is copied into m_value
// m_link_valid becomes false
// Data becomes autonomous again
```

### ABI Cast

The system uses an **ABI-based dynamic cast** to handle type conversions:

```cpp
// Compatibility check
bool canConnect = AbiCast::can_dynamic_cast(
    source->getTypeInfo(),  // typeid(SourceType)
    dest->getTypeInfo()     // typeid(DestType)
);

// Actual cast
const T* value = AbiCast::abi_dynamic_cast<T>(
    source->getValueVoid(),
    source->getTypeInfo()
);
```

**Advantage**: Enables connection between compatible types (e.g., `Vec3f` → `Vec3d`) without expensive C++ RTTI.

## Supported Data Types

### Basic Types

```cpp
DataLinkIn<int> d_integer;
DataLinkIn<double> d_real;
DataLinkIn<bool> d_boolean;
DataLinkIn<std::string> d_text;
```

### Geometric Types

```cpp
DataLinkIn<Vec3> d_position;      // 3D vector
DataLinkIn<Mat3x3> d_rotation;    // 3x3 matrix
DataLinkIn<Quat> d_orientation;   // Quaternion
DataLinkIn<Rigid> d_transform;    // Rigid transformation
```

### Containers

```cpp
DataLinkIn<std::vector<Vec3>> d_points;
DataLinkIn<std::map<std::string, double>> d_parameters;
```

### Custom Types

```cpp
struct MyData {
    int id;
    Vec3 position;
};

DataLinkIn<MyData> d_custom;
```

**Requirements** for custom types:
- Default constructor
- Copy operator (for `DataLinkInOut`)
- `operator<<` for `getValueString()` (optional)

## Connection and Disconnection

### Programmatic Connection

```cpp
// Get connectables
BaseDataSignal* source = node1->getDataOut("position");
BaseDataSignal* dest = node2->getDataIn("input");

// Check compatibility
if (dest->canConnect(source)) {
    dest->connect(source);
}
```

### Cycle Detection

The system prevents creating **cycles in the data graph**:

```cpp
bool ConnectableData<T>::canConnect(BaseDataSignal* c) const {
    // Check we're not connecting to ourselves
    BaseDataSignal* incoming = c;
    while (incoming) {
        if (incoming == this) return false;  // Cycle detected!
        incoming = incoming->getLinked();
    }
    return true;
}
```

### Automatic Disconnection

Links automatically break when source is destroyed:

```cpp
void ConnectableData<T>::connect(BaseDataSignal* l) {
    // Destruction callback
    l->add_delete_callback(this, [this]() {
        this->disconnect(this->m_link);
    });
}
```

## Data Signals

Each data emits **signals** when state changes:

### Modification Signal

```cpp
void ConnectableData<T>::endEdit() {
    m_modifications++;
    update_validity();
    signal_modification.notify_event(this);  // Notify listeners
}
```

Usage:
```cpp
// A task can subscribe to modifications
data->signal_modification.add_input_on_event(
    task_input,
    trampoline
);
```

### Validation/Invalidation Signal

```cpp
void ConnectableData<T>::update_validity() {
    bool last_valid = m_valid;
    m_valid = updateDataValid();

    if (!last_valid && m_valid)
        signal_validation.notify_event(this);
    else if (last_valid && !m_valid)
        signal_invalidation.notify_event(this);
}
```

## Complete Example

### Node Definition with Data Links

```cpp
class TransformNode : public TaskNode {
public:
    // Inputs
    DataLinkIn<Vec3> d_translation;
    DataLinkIn<Quat> d_rotation;

    // Output
    DataLinkOut<Rigid> d_transform;

    // Configurable parameter
    DataLinkInOut<double> d_scale;

    TransformNode()
        : d_translation(_init("translation", "Position", this))
        , d_rotation(_init("rotation", "Orientation", this))
        , d_transform(_init("transform", "Transformation", this))
        , d_scale(_init(1.0, "scale", "Scale", this))
    {}

    void finalize() override {
        TaskNode::finalize();

        // Create computation task
        new ComputeTask(this);
    }

    class ComputeTask : public LocalTask {
        TransformNode* m_node;

    public:
        ComputeTask(TransformNode* n)
            : LocalTask(_init("compute", "Compute transform", n))
            , m_node(n)
        {
            // Trigger when inputs change
            new TaskInput_OnValue<Vec3>(
                _init("onTranslation", "", this),
                &m_node->d_translation,
                &ComputeTask::compute
            );

            new TaskInput_OnValue<Quat>(
                _init("onRotation", "", this),
                &m_node->d_rotation,
                &ComputeTask::compute
            );

            new TaskInput_OnValue<double>(
                _init("onScale", "", this),
                &m_node->d_scale,
                &ComputeTask::compute
            );
        }

        void compute(void*) {
            // Get values
            Vec3 t = m_node->d_translation.getValue();
            Quat r = m_node->d_rotation.getValue();
            double s = m_node->d_scale.getValue();

            // Compute
            Rigid result;
            result.setOrigin(t);
            result.setOrientation(r);
            result.setScale(s);

            // Write output
            m_node->d_transform.beginEdit() = result;
            m_node->d_transform.endEdit();
        }
    };
};
```

### Usage

```cpp
// Create nodes
auto transform = make_node<TransformNode>();
auto source1 = make_node<DataNode<Vec3>>();
auto source2 = make_node<DataNode<Quat>>();

// Configure
source1->beginEdit() = Vec3(1, 2, 3);
source1->endEdit();

source2->beginEdit() = Quat::identity();
source2->endEdit();

// Connect
transform->d_translation.connect(source1.get());
transform->d_rotation.connect(source2.get());

// Compute task executes automatically
```

## Best Practices

### 1. Always Use beginEdit/endEdit

```cpp
// CORRECT
output.beginEdit() = newValue;
output.endEdit();

// INCORRECT (doesn't notify listeners)
output.beginEdit() = newValue;
// endEdit() forgotten!
```

### 2. Check isValid() Before Reading

```cpp
// CORRECT
if (input.isValid()) {
    auto val = input.getValue();
    // processing
}

// INCORRECT
auto val = input.getValue();  // May be undefined
```

### 3. Use Appropriate Requirements

```cpp
// Task only executes if data is valid
TaskRequirement_DataValid req(
    _init("dataValid", "Valid data", this),
    &d_input
);
```

### 4. Avoid Modifications in getValue()

```cpp
// INCORRECT
const T& getValue() const {
    m_value = compute();  // Modification in const!
    return m_value;
}

// CORRECT
template<class T>
void update() {
    m_value = compute();
    endEdit();
}
```

## Performance

| Operation | Cost |
|-----------|------|
| `getValue()` on local value | ~1 ns (direct access) |
| `getValue()` on active link | ~5-10 ns (indirection) |
| `beginEdit()` on local value | ~1 ns |
| `beginEdit()` on active link | ~50-100 ns (copy) |
| `endEdit()` | ~10-50 ns + notification |
| `connect()` | ~100-500 ns |
| `disconnect()` | ~50-100 ns |

**Automatic optimizations**:
- Cast offset memorized
- Pointer caching
- No RTTI at runtime
