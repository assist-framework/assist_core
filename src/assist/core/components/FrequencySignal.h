#pragma once

#include <assist/core/components/RTScheduler.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/VectorGraph.h>

namespace assist::core {

/**
 * @brief Class that tracks the elapsed time between events and stores the frequency data.
 *
 * The `FrequencySignal` class listens for scheduling events and reads the time
 * elapsed between each event. These values are then stored in a `VectorGraph<double>`,
 * which can be used for performance analysis or real-time adjustments.
 */
class FrequencySignal : public core::TaskNode {
public:

    /**
     * @brief Input signal for the task node.
     *
     * This signal represents an event of type `RTEvent` and is used to trigger the
     * update of the frequency data. It acts as the input for the task node, activating
     * the `update_frequency` method when the signal is received.
     */
    SignalIn<TaskEvent_Any> d_signal;

    /**
     * @brief A parameter that stores frequency data.
     *
     * The `d_frequency` parameter holds a `VectorGraph<double>` that stores
     * the elapsed times between events. This data is updated in real-time and can
     * be used for performance analysis or adjustments based on event timing.
     */
    DataOut<VectorGraph<double>> d_frequency;

    LocalTask m_task_update_frequency;

    /**
     * @brief Constructor for the FrequencySignal class.
     *
     * Initializes the `d_signal` with a description "link to scheduling data" and
     * `d_frequency` with a description "Stores the elapsed time between events for real-time analysis".
     * It also installs the `update_frequency` task, which will be triggered when the signal is received.
     */
    FrequencySignal()
    : d_signal(_init("signal", "link to scheduling data"))
    , d_frequency(_init("frequency", "Stores the elapsed time between events for real-time analysis"))
    , m_task_update_frequency(_init(&FrequencySignal::update_frequency,"update_frequency", "Fill the data 'frequency' with the duration between a signal is received on 'signal'")) {

        // Registers the task "update_frequency" to be called when a signal is received.
        m_task_update_frequency
        .addInputs(core::TaskInput_OnSignal::create({&d_signal}));

        m_initialized = false;
    }

    /**
     * @brief Reads and stores the elapsed time from the event into the frequency data.
     *
     * This function is triggered by a task event and reads the elapsed time
     * from the associated `RTEvent` object using `getEllapsed()`. The elapsed
     * time is then inserted into the `d_frequency` parameter, which stores
     * the frequency data. The operation is performed within an edit session
     * to ensure the data is correctly updated and committed.
     *
     * @param ev The task event that triggers the update. It is expected to contain
     *           an `RTEvent` that provides the elapsed time since the last event.
     */
    void update_frequency(core::TaskEvent* /*ev*/) {
        auto now = std::chrono::high_resolution_clock::now();

        if (m_initialized) {
            auto diff = std::chrono::duration_cast<std::chrono::microseconds>(now - m_time_point).count() / 1000.0;
            // Begin editing the frequency data.
            d_frequency.beginEdit().insert(diff);
            // End editing the frequency data and commit the changes.
            d_frequency.endEdit();
        }

        m_initialized = true;
        m_time_point = now;
    }

private:
    std::chrono::high_resolution_clock::time_point m_time_point;
    bool m_initialized;
};

}  // namespace assist::core
