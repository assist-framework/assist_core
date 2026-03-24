#pragma once

#include <assist/core/components/RTScheduler.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/VectorGraph.h>
#include <assist/core/model/tasks/TaskInputs.h>

namespace assist::core {

/**
 * @brief Class that tracks the elapsed time between events and stores the frequency data.
 *
 * The `FrequencySignal` class listens for scheduling events and reads the time
 * elapsed between each event. These values are then stored in a `VectorGraph<double>`,
 * which can be used for performance analysis or real-time adjustments.
 */
class FrequencySignal : public core::SimpleTaskNode, public core::TaskInput_OnAnySignal {
public:
    static const char* getDescription() {
        return R"(
**FrequencySignal** is a real-time component for tracking the elapsed time between events and updating frequency data for performance monitoring and analysis.

Tracks elapsed time between events and stores frequency data in real-time.
Used for performance analysis and monitoring event frequencies.
)";
    }
    /**
     * @brief A parameter that stores frequency data.
     *
     * The `d_frequency` parameter holds a `VectorGraph<double>` that stores
     * the elapsed times between events. This data is updated in real-time and can
     * be used for performance analysis or adjustments based on event timing.
     */
    DataOut<VectorGraph> d_frequency;

    /**
     * @brief Constructor for the FrequencySignal class.
     *
     * Initializes the `d_signal` with a description "link to scheduling data" and
     * `d_frequency` with a description "Stores the elapsed time between events for real-time analysis".
     * It also installs the `update_frequency` task, which will be triggered when the signal is received.
     */
    FrequencySignal()
    : TaskInput_OnAnySignal("signal","Signal executing the task")
    , d_frequency(_init("frequency", "Stores the elapsed time between events for real-time analysis"))
    {
        m_initialized = false;
    }

    void on_any_signal() override {
        auto now = std::chrono::high_resolution_clock::now();

        if (m_initialized) {
            auto diff = std::chrono::duration_cast<std::chrono::microseconds>(now - m_time_point).count() / 1000.0;
            // Begin editing the frequency data.
            d_frequency.beginEdit().insert("frequency",diff);
            // End editing the frequency data and commit the changes.
            d_frequency.endEdit();
        }

        m_initialized = true;
        m_time_point = now;
    }

private:
    bool m_initialized;
    std::chrono::high_resolution_clock::time_point m_time_point;
};

}  // namespace assist::core
