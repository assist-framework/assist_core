\page assist_core_signals Signals and Event System

# Signal and Event System

## Overview

The **assist_core** signal system is an **event-driven programming** mechanism enabling task execution orchestration. It is inspired by the Observer pattern but optimized for performance and type safety.

## Fundamental Concepts

### Signal

A signal is a **typed notification channel** that can be listened to by tasks:

```cpp
template<class EV>
class Signal {
    void notify(EV* event);              // Emit event
    void notify_event(Args... args);     // Create and emit event
};
```

- **EV**: Event type (must be constructible)
- **Strong typing**: Only tasks waiting for this event type can receive the notification

### Event

Data structure transmitted during notification:

```cpp
struct MyEvent {
    int value;
    MyEvent(int v) : value(v) {}
};

// Emission
signal.notify_event(42);  // Creates MyEvent(42) and notifies
```

### Listener Task (TaskInput)

A task can subscribe to a signal via an **input**:

```cpp
class MyTask : public LocalTask {
    TaskInput_OnSignal<MyEvent> d_input;

    void onEvent(MyEvent* ev) {
        // Called when signal is emitted
    }
};
```

## Signal Types

### 1. SignalOut (Output)

Signal emitted by a task to notify changes or trigger other tasks:

```cpp
class MyNode : public TaskNode {
public:
    SignalOut<MyEvent> d_signal;

    MyNode() : d_signal(_init("signal", "Description", this)) {}

    void trigger() {
        d_signal.notify_event(data);  // Notifies all connected
    }
};
```

### 2. DataNode Signals

Each DataNode has three intrinsic signals:

```cpp
class BaseDataSignal {
    Signal<TaskEvent_Modification> signal_modification;
    Signal<TaskEvent_DataValidation> signal_validation;
    Signal<TaskEvent_DataInvalidation> signal_invalidation;
};
```

- **Modification**: Data value has changed
- **Validation**: Data has become valid
- **Invalidation**: Data has become invalid

### 3. Connection Signals

Connectables notify their connections:

```cpp
Signal<TaskEvent_Connection> signal_connection;
Signal<TaskEvent_Disconnection> signal_disconnection;
```

## Execution Mechanism

### Task Execution Order

When a signal is emitted, inputs are executed in **execID order**:

```cpp
template<class EV>
void Signal<EV>::notify(EV* ev) const {
    // 1. Execute REQUIREMENTS first (no specific order)
    for (auto& req : m_tasks_requirements) {
        req.trampoline.fct(req.trampoline.call, ev);
    }

    // 2. Execute INPUTS in execID order
    for (size_t i = 0; i < m_tasks_inputs.size(); ++i) {
        auto& e = m_tasks_inputs[i];
        BaseLocalTask* task = e.input->getTask();

        if (task->m_executing) {
            // Cycle detected in call graph
            cerr << "Loop detected! Aborting." << endl;
            continue;
        }

        task->m_executing = true;
        task->m_numberOfExecution++;

        e.trampoline.fct(e.trampoline.call, ev);  // Actual call

        task->m_executing = false;
    }
}
```

### Cycle Detection

The `m_executing` flag enables **cycle detection in the graph**:
- If a task is already executing when we try to re-execute it
- This indicates a circular dependency

## TaskInput: Listening Modes

### 1. TaskInput_OnSignal

Triggers task when signal is emitted:

```cpp
class MyTask : public LocalTask {
    TaskInput_OnSignal<RTEvent> d_input;

    MyTask() : d_input(
        _init("onSignal", "Trigger", this),
        &MyTask::onSignal  // Called method
    ) {}

    void onSignal(RTEvent* ev) {
        // Execution triggered by signal
    }
};
```

### 2. TaskInput_OnAnySignal

Triggers task when **any** connectable signal is emitted:

```cpp
TaskInput_OnAnySignal d_input;

MyTask() : d_input(
    _init("onAny", "On any change", this),
    &MyTask::onAnyChange
) {}
```

### 3. TaskInput_OnValue

Triggers task when **data value changes**:

```cpp
TaskInput_OnValue<Vec3> d_input;

MyTask() : d_input(
    _init("onValue", "On value change", this),
    &MyTask::onValueChange
) {}
```

### 4. TaskInput_Condition

Triggers task when a **condition** becomes true:

```cpp
TaskInput_Condition d_input;

MyTask() : d_input(
    _init("condition", "Execution condition", this),
    [this]() { return d_ready.getValue(); },  // Lambda condition
    &MyTask::onConditionTrue
) {}
```

## TaskRequirement: Dependencies

Requirements are **execution conditions** that must be satisfied before inputs are triggered:

```cpp
class MyTask : public LocalTask {
    TaskRequirement_DataValid d_requirement;
    TaskInput_OnSignal<MyEvent> d_input;

    MyTask()
        : d_requirement(_init("dataValid", "Valid data", this), &d_data)
        , d_input(_init("input", "Main input", this), &MyTask::execute)
    {}
};
```

### Requirement Types

| Type | Condition |
|------|-----------|
| `TaskRequirement_DataValid` | Linked data is valid |
| `TaskRequirement_Connected` | Link is connected |
| `TaskRequirement_AlwaysTrue` | Always true |
| `TaskRequirement_Condition` | Custom lambda |

## Connecting Signals

### Via UI

In the graphical interface, connections are made by **drag & drop** between:
- Task's SignalOut
- Another task's TaskInput

### By Code

```cpp
// Get signals
BaseSignalOut* out = task1->getOutputSignal("signal");
TaskInput_BaseConnectable* in = task2->getInput("input");

// Connect
if (out->acceptEventType(typeid(MyEvent))) {
    Signal<MyEvent>* signal = static_cast<Signal<MyEvent>*>(out->getSignal());
    signal->add_input_on_event(input, trampoline);
}
```

## Special Signals

### Context Signals

Context emits signals for node management:

```cpp
// Node creation
void Context::notify_add(BaseNode* n) {
    for (auto& callback : m_modification_call_back) {
        callback->node_created(n);
    }
}

// Node deletion
void Context::notify_del(BaseNode* n) {
    for (auto& callback : m_modification_call_back) {
        callback->node_delete(n);
    }
}
```

### Data Modification Signals

Each data modification emits a signal:

```cpp
template<class T>
void ConnectableData<T>::endEdit() {
    this->m_modifications++;
    update_validity();
    signal_modification.notify_event(this);  // Notifies listeners
}
```

## Best Practices

### 1. Avoid Cycles

```cpp
// ERROR: A triggers B, B triggers A
class A : public LocalTask {
    SignalOut<Event> d_signalA;
    TaskInput_OnSignal<Event> d_inputFromB;
};

class B : public LocalTask {
    SignalOut<Event> d_signalB;
    TaskInput_OnSignal<Event> d_inputFromA;
};
```

### 2. Use Appropriate Requirements

```cpp
// CORRECT: Check that data is valid
TaskRequirement_DataValid req;
TaskInput_OnSignal<Event> input;

// Input will only execute if req is satisfied
```

### 3. Minimize Work in Handlers

```cpp
// CORRECT: Short work
void onSignal(Event* ev) {
    processQuickly(ev);
}

// AVOID: Long blocking work
void onSignal(Event* ev) {
    longComputation();  // Blocks entire graph!
}
```

### 4. Type Your Events

```cpp
// CORRECT: Specific event
struct ComputedData {
    Vec3 position;
    double energy;
};

// AVOID: Too generic event
struct GenericEvent {
    void* data;  // Loses type safety
};
```

## Performance

The signal system is optimized for:

- **Zero dynamic allocation** during notification
- **Cache-friendly**: Listeners stored contiguously
- **Inlining**: Trampolines often inlined by compiler
- **No expensive RTTI**: Uses `typeid` only at connection

Typical measurements (on modern CPU):
- Signal notification: ~10-50 ns
- Dispatch with trampoline: ~50-100 ns
- Simple task execution: ~100-500 ns
