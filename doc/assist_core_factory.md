\page assist_core_factory Factory System

# The Factory System

## Overview

The factory system in **assist_core** enables **dynamic creation** of nodes from text descriptions or meta-information. It consists of two complementary mechanisms:

1. **ObjectFactory**: Node creation by type introspection
2. **TreeFactory**: Function dispatch by type hierarchy

## ObjectFactory

### Purpose

Enable node creation without knowing their types at compile time:
```cpp
// Dynamic creation from a class name
auto node = ObjectFactory::create(description);
```

### Architecture

```
ObjectFactory (singleton)
    │
    ├── FactoryIterator<ClassEntry>
    │       └── Iterates over class entries
    │
    └── ClassEntry (metadata)
            ├── NodeClassEntry<T>    → Creates TaskNodes
            ├── DataClassEntry<T>   → Creates DataNodes
            └── BlockClassEntry<T> → Creates BlockNodes
```

### Registering a Class

#### For a TaskNode

```cpp
class MyNode : public TaskNode {
public:
    static const char* getDescription() {
        return "My custom node";
    }
};

// Global registration
static ObjectFactory::RegisterObject registerObject()
    .add<MyNode>(MyNode::getDescription());
```

#### For a DataNode

```cpp
// Automatic DataNode creation for a given type
static ObjectFactory::RegisterData registerData()
    .add<MyDataType>("Description");
```

### Internal Mechanism

#### Step 1: Factory Registration

```cpp
template<class T, class FACTORY>
static int register_factory(FACTORY* f) {
    size_t hash = typeid(T).hash_code();
    getFactories()[hash] = f;  // Associates type → factory
}
```

#### Step 2: Entry Registration

```cpp
template<class T>
static void register_entry_to_factory(ClassEntry::SPtr entry) {
    size_t hash = typeid(T).hash_code();
    getFactories()[hash]->register_entry(entry);
}
```

#### Step 3: Dynamic Creation

```cpp
static shared_ptr<BaseNode> create(BaseObjectDescription* arg) {
    // Iterate over all factories
    for (auto& [hash, factory] : getFactories()) {
        ClassEntry::SPtr entry = factory->getEntry(arg);
        if (entry) return entry->create();  // Calls constructor
    }
    return nullptr;
}
```

### ClassEntry

Meta-information about a registered class:

```cpp
class ClassEntry {
    virtual string getClassName() const = 0;      // "MyNode"
    virtual string getTemplateName() const = 0;   // ""
    virtual string getNamespaceName() const = 0;  // "assist::core"
    virtual const type_info& getType() = 0;      // typeid(MyNode)
    virtual shared_ptr<BaseNode> create() = 0;   // new MyNode()
    const char* getDescription();                  // "Description"
};
```

### Advanced Usage

#### Search by Name

```cpp
BaseObjectDescription desc;
desc.className = "MyNode";
desc.namespaceName = "assist::core";

auto node = ObjectFactory::create(&desc);
```

#### Iterating over Classes

```cpp
for (auto factory : ObjectFactory::getFactories()) {
    auto it = factory.second->iterator();
    while (!it->end()) {
        ClassEntry* entry = it->getEntry();
        cout << entry->getClassName() << endl;
        it->next();
    }
}
```

## TreeFactory

### Purpose

Function dispatch by type hierarchy without using the vtable:

```cpp
// Calls the most specific handler for the object's actual type
TreeFactory<Tag, Return, Args...>::invoke(obj, args...);
```

### Architecture

```
TreeFactory<Tag, Return, Args...> (root)
    │
    ├── TypeA ──→ HandlerA
    │    └── TypeB ──→ HandlerB
    │         └── TypeC ──→ HandlerC
    │
    └── TypeD ──→ HandlerD
```

### Declaration

```cpp
// TagFactory: identifies the factory (enables multiple independent factories)
// Return: return type of handlers
// Args...: additional argument types

template<class TagFactory, class Return, class... Args>
class TreeFactory {
    using Handler = function<Return(void*, Args...)>;
};
```

### Registering a Handler

```cpp
struct MyTag {};  // Unique tag for this factory

// Registration
TreeFactory<MyTag, void, int>::add<MyType>([](MyType* obj, int arg) {
    // Handler specific to MyType
    obj->method(arg);
});
```

### Invocation

```cpp
Base* ptr = new MyType();  // Actual type: MyType

// Dispatches to MyType's handler (or closest parent)
TreeFactory<MyTag, void, int>::invoke(ptr, 42);
```

### Dispatch Mechanism

1. **Get actual type** via `typeid(*ptr)`
2. **ABI cast** via `AbiCast::abi_dynamic_cast` to get real pointer
3. **Search tree** for most specific handler
4. **Call handler** with casted pointer

```cpp
static inline Return invoke(void* data, const type_info& runtime_type, Args... args) {
    // Iterate root's children
    for (const auto& child : getRoot()->m_childs) {
        if (child->canCast(runtime_type)) {
            return child->doInvoke(data, runtime_type, forward<Args>(args)...);
        }
    }
    return TagFactory::defaultHandler(data, runtime_type, forward<Args>(args)...);
}
```

### Typical Usage: Type Conversion

```cpp
struct TypeConvTag {};

// Register specific converters
TreeFactory<TypeConvTag, void*, const type_info>::add<Vec3>([](void* src, const type_info& dst) {
    if (dst == typeid(Vec3d)) {
        return new Vec3d(*(Vec3*)src);
    }
    return nullptr;
});

// Usage
void* result = TreeFactory<TypeConvTag, void*, const type_info>::invoke(vec, typeid(Vec3d));
```

## Comparison of the Two Factories

| Feature | ObjectFactory | TreeFactory |
|---------|---------------|-------------|
| **Purpose** | Object creation | Function dispatch |
| **Key** | Class name + namespace | Type hierarchy |
| **Return** | `shared_ptr<BaseNode>` | Configurable generic type |
| **Usage** | Serialization, UI | Visitors, conversions |
| **Extension** | Adding ClassEntry | Adding handlers |

## Complete Example

### Node Definition

```cpp
// MyComponent.h
#pragma once
#include <assist/core/model/nodes/TaskNode.h>

namespace myplugin {

class MyComponent : public assist::core::TaskNode {
public:
    static const char* getDescription() {
        return R"(
            **MyComponent** is a demonstration node.
            It illustrates factory registration.
        )";
    }

    MyComponent();
    void finalize() override;

private:
    assist::core::Params<double> d_coefficient;
    assist::core::DataLinkIn<assist::core::Vec3> d_input;
    assist::core::DataLinkOut<assist::core::Vec3> d_output;
};

} // namespace myplugin
```

### Registration

```cpp
// MyComponent.cpp
#include "MyComponent.h"

namespace myplugin {

// Automatic registration at plugin loading
static assist::core::ObjectFactory::RegisterObject registerMyComponent()
    .add<MyComponent>();

MyComponent::MyComponent()
    : d_coefficient(_init(1.0, "coeff", "Multiplier coefficient"))
    , d_input(_init("input", "Input vector", this))
    , d_output(_init("output", "Output vector", this))
{}

void MyComponent::finalize() {
    TaskNode::finalize();
    // Additional configuration
}

} // namespace myplugin
```

### Dynamic Usage

```cpp
// Creation from description
assist::core::BaseObjectDescription desc;
desc.className = "MyComponent";
desc.namespaceName = "myplugin";

auto node = assist::core::ObjectFactory::create(&desc);
if (node) {
    cout << "Node created: " << node->getName() << endl;
}
```

## Best Practices

1. **Always provide a description** via `getDescription()`
2. **Use appropriate namespace** to avoid naming conflicts
3. **Call `finalize()`** in factory constructors
4. **Avoid circular dependencies** in registration
5. **Test dynamic creation** in unit tests
