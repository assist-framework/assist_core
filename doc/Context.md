# Assist Core Overview: The Context System

In the heart of Assist lies a fundamental concept: the **Context**.

The Context acts as the **central container and orchestrator** of all logical elements in the system. It is responsible for managing the **nodes** (data and tasks), handling relationships between them, and maintaining internal state throughout execution.

## 🔧 What Is a Context?

The Context represents a **global workspace** in which Assist components operate. Every node — whether it’s a data node or a task node — exists inside a single shared Context. When Assist is running, a single `root context` is used as the default execution environment.

Think of it as a **canvas** where all computational elements are dropped, connected, executed, and eventually cleaned up.

---

## 🧱 What Does the Context Manage?

### ✅ Nodes
- The core building blocks of Assist.
- Nodes can represent either **data sources**, **processing units**, or **execution logic**.
- Every node has a unique name and is tracked within the Context.

### ✅ Data Nodes
- Represent inputs, parameters, or intermediate values.
- Stored and managed through a fast-access interface to enable efficient retrieval and linkage.

### ✅ Task Nodes
- Represent executable logic (like computational tasks).
- The Context allows tasks to be added, removed, or located by name.
- Tasks can be dynamically connected to data or other tasks.

---

## ⚙️ How It Works (Internally)

The Context supports the following operations:

- **Adding/removing nodes**: New nodes are registered and tracked. When a node is removed, callbacks and cleanup are automatically handled.
- **Access by name**: Nodes, data, or tasks can be searched by their unique identifiers.
- **Efficient lookup**: A type-aware fast-access mechanism enables quick searches for nodes of a specific type (e.g., all data nodes).
- **Modification tracking**: The system supports callbacks whenever nodes are added or deleted. This is useful for GUI tools, state management, or undo/redo mechanisms.
- **Initialization**: Once all nodes are added, the Context can initialize them in sequence.

---

## 📦 Internal Data Handling

The Context owns an internal data container, which is used for storing state or shared values across the system. This is essential for passing metadata or runtime parameters between various Assist modules.

---

## 🧠 Why It Matters

The Context enables Assist to be:

- **Modular**: New components can be plugged in and recognized automatically.
- **Reactive**: The system can react to structural changes via callbacks.
- **Fast**: The type-aware access design ensures scalability.
- **Centralized**: All logic lives within a single, well-contained space.

---

## 🔄 Lifecycle

Here’s a simplified overview of how the Context typically operates:

1. **Creation**: The root context is created the first time it’s requested.
2. **Node registration**: Plugins or systems create and register nodes in the context.
3. **Linking**: Nodes connect to each other (data-to-task, task-to-task, etc.).
4. **Execution**: Tasks are executed using the linked data.
5. **Cleanup**: Nodes can be cleared or removed dynamically.

---

## 🧪 Bonus: Extensibility

Thanks to the `ContextModificationCallback` system, developers can extend Assist by:
- Monitoring when nodes are created/deleted
- Updating UI or triggering other side effects
- Synchronizing state between the core and plugins

---

## 🗂 Related Components

- `BaseNode`, `DataNode`, `TaskNode`: The types of nodes handled by the context.
- `ObjectFactory`: Often used alongside the context to create and register components.
- `InternalDataContainer`: The generic key-value data store inside the context.

---

## 📌 Summary

> The Context is the beating heart of Assist. It connects, manages, and initializes all data and computation within the system, providing the structured backbone required for scalable and modular plugin-based development.

