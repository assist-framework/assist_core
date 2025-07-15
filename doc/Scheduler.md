# 🕒 Scheduler — Periodic Task Execution Engine

The `Scheduler` is a lightweight utility that enables you to **periodically execute functions** with fine control over timing, execution frequency, and task lifecycle.

It's particularly useful in real-time applications, simulations, or when certain updates (like sensor polling or UI refreshes) need to happen on a regular basis.

---

## ✅ Quick Example

```cpp
#include <assist/core/helper/Scheduler.h>

// Define a task to run repeatedly
void updateTask() {
    std::cout << "Task updated!" << std::endl;
}

int main() {
    // Register a scheduled task to run every 100ms
    auto& task = assist::core::helper::Scheduler::addScheduler(
        (void*)1,                // Unique identifier (can be a pointer to an object)
        "UpdateTask",            // Descriptive task name
        updateTask,              // Function to execute
        100.0                    // Interval in milliseconds
    );

    // Start the scheduler (this call is blocking)
    assist::core::helper::Scheduler::start();

    return 0;
}
```

---

## 🔧 Core API Overview

### 🟢 `addScheduler(...)`

Registers a function to be periodically executed.

```cpp
SchedulingData& addScheduler(
    const void* key,             // Unique task identifier
    const std::string& name,     // Task name
    SchedulingFunction f,        // Function to execute
    double interval_ms = 0.0     // Interval in milliseconds (≤ 0 = execute every loop)
);
```

- `key`: A unique pointer (can be `this` or any address to distinguish tasks).
- `name`: A human-readable task name (for debugging).
- `f`: The function to run periodically.
- `interval_ms`: Time between executions. If `≤ 0`, the function runs as fast as possible.

---

### 🔴 `removeScheduler(...)`

Removes a previously registered task.

```cpp
void removeScheduler(const void* key);
```

- Safely removes the task on the next iteration loop.

---

### ▶️ `start()` / ⏹️ `stop()`

Starts or stops the scheduler loop.

```cpp
void start();  // Starts the main scheduler loop (blocking)
void stop();   // Stops the scheduler loop
```

> `start()` is **blocking**. You should call it at the end of your setup.

---

### ⏸️ `pause()` / 🔁 `unpause(...)`

Temporarily pause the currently executing task and optionally resume a specific one.

```cpp
void pause();                          // Pauses the currently executing task
void unpause(const void* taskKey);     // Resumes the specified task
```

- Use `pause()` to suspend the current task's execution and yield control.
- Use `unpause(key)` to resume a specific task previously paused.

---

### ⏳ `executeLater(...)`

Schedules asynchronous functions to be run at the end of the main update loop.

```cpp
void executeLater(
    SchedulingFunction f,             // Function to run later
    SchedulingFunction callback = {}  // Optional callback after `f`
);
```

Useful for deferring work that should not block the current update loop.

---

### 📈 `getFPS()`

Returns how many times per second the scheduler loop has executed.

```cpp
unsigned getFPS();
```

You can also access per-task FPS by checking the `SchedulingData` of the task.

---

### 🔎 Utility Functions

```cpp
bool hasSchedulingData(const void* key);            // Check if a task exists
SchedulingData* getSchedulingData(const void* key); // Get task metadata
const void* getCurrentProcess();                    // Get the currently running task
```

---

## 🧹 Cleanup Support

If you want to execute cleanup logic when the scheduler is stopped:

```cpp
void addCleanup(void* key, std::function<void()> f);
void removeCleanup(void* key);
```

Use `addCleanup()` to register per-module or per-object cleanup callbacks.

---

## 🧠 SchedulingData Structure

Each scheduled task is internally tracked via a `SchedulingData` structure:

```cpp
struct SchedulingData {
    std::string m_name;         // Name of the task
    double m_ellapsed;          // Time since last execution
    double m_desiredEllapsedTime; // Target interval
    time_point m_update_timer;  // Last execution time
    SchedulingFunction m_function; // The function to call
    bool m_pause;               // Pause state
    unsigned m_nexec;           // Number of executions in current second
    unsigned m_fps;             // Execution rate (computed once per second)
};
```

---

## 🔁 How It Works Internally

- A blocking main loop (`start()`) iterates over all registered tasks.
- Tasks are executed based on their timing constraints.
- Paused tasks are skipped.
- Asynchronous functions (`executeLater`) are executed after all periodic tasks.

---

## 📝 Notes

- The `Scheduler` is single-threaded.
- Use unique `key` values to prevent conflicts.
- Use `pause()` + `unpause()` to create controlled execution states.
- You can hot-remove tasks without worrying about thread safety.

---

## 💡 Tips

- For real-time or soft real-time needs, combine this scheduler with `AdvancedTimer` profiling.
- Use descriptive task names to debug performance.
- You can create layered schedulers for modular components.
