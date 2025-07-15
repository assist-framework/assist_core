# 🏭 Object Factory System (assist::core)

This document explains how the **ObjectFactory system** works in the `assist::core` namespace. It covers the key components and their relationships, particularly how dynamic instantiation is achieved via class metadata and registration.

---

## 📦 Overview

The ObjectFactory pattern enables instantiating various types (nodes, data, tasks...) **at runtime**, using **type information**, **string identifiers**, and **registration mechanisms**.

Objects are created via:
- A matching **ClassEntry** (registered description of a class),
- Which provides a `create()` function returning a `BaseNode::SPtr`.

---

## 🔧 Key Components

### 1. `ClassEntry` (Abstract)

A base class representing a factory entry for a single class.

```cpp
class ClassEntry {
public:
    virtual BaseNode::SPtr create() = 0;
    virtual const std::type_info & getType() = 0;

    const std::string _className;
    const std::string _namespaceName;
    const std::string _templateName;
    const char * _description;
};
```

Each `ClassEntry` holds metadata about:
- The class name
- Its namespace
- Its template name
- A description (human-readable)
  
These are decoded from `typeid(T)` using `NameDecoder`.

---

### 2. `DataClassEntry<T>` & `NodeClassEntry<T>`

Templates that specialize `ClassEntry` for actual instantiable types.

```cpp
template<class T>
class NodeClassEntry : public ClassEntry {
public:
    BaseNode::SPtr create() override {
        return BaseNode::SPtr(new T());
    }

    const std::type_info & getType() override { return typeid(T); }
};
```

`DataClassEntry` wraps `DataNode<T>` instead.

---

### 3. `ObjectFactory` (Abstract)

The base factory class that:
- **Registers** and **retrieves** `ClassEntry` instances
- **Creates** objects using those entries

```cpp
class ObjectFactory {
public:
    static BaseNode::SPtr create(BaseObjectDescription* arg);
    static int register_factory<T>(FACTORY*);
    static void register_entry_to_factory<T>(ClassEntry::SPtr);
    virtual void register_entry(ClassEntry::SPtr) = 0;
};
```

#### 🔁 Factory Lookup

Factories are stored in a static map:
```cpp
static std::map<size_t, ObjectFactory* > s_factories;
```

Keys are generated from `typeid(T).hash_code()`.

---

### 4. `GenericFactory`

A concrete `ObjectFactory` implementation using a `std::set` of entries.

```cpp
class GenericFactory : public ObjectFactory {
    std::set<ClassEntry::SPtr> m_entries;

    FactoryIterator<core::ClassEntry>::SPtr iterator() const override;
    void register_entry(ClassEntry::SPtr arg) override;
};
```

Used for `TaskNode`, `BaseDataNode`, and `BaseNode`.

---

### 5. `RegisterObject`

Helper class used to register objects easily.

```cpp
RegisterObject().add_task<MyTask>("My task description");
```

Internally:
- Creates a `NodeClassEntry<MyTask>`
- Registers it in the `ObjectFactory` for `TaskNode`

---

## 🧠 Object Creation Flow

1. `ObjectFactory::create(BaseObjectDescription*)` is called
2. Factory iterates over registered entries to match class/template/namespace
3. Calls the `create()` method of the matching `ClassEntry`
4. Sets metadata via `ObjectFactory::setup(...)`

---

## 🧪 Example Usage

```cpp
RegisterObject()
    .add_task<MyTask>("Processes audio")
    .add_data<MyData>("Audio buffer");
```

Then, at runtime:

```cpp
BaseObjectDescription desc;
desc.className = "MyTask";
desc.namespaceName = "my::ns";
auto node = ObjectFactory::create(&desc);
```

---

## 🛠 Utilities

### `generateUniqueName(...)`
Ensures each created node has a unique name by incrementing a counter and checking availability in the `Context`.

---

## 📌 Notes

- `getType()` allows for RTTI-based type checking.
- No de-registration mechanism is present.
- Thread safety is not guaranteed (map insertions are unchecked).
- Factories must be registered **before use**, or runtime errors occur.

---

## 🗂 Related Files

- `ClassEntry.h`: Definitions of entry classes
- `BaseNode.h`: Node interface
- `DataNode.h`: For `DataClassEntry`
- `Context.h`: Required by `generateUniqueName`
- `NameDecoder.h`: Used for demangling type names
