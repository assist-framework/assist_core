#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/model/tasks/TaskRequirements.h>

#include <algorithm>
#include <string>
#include <vector>

namespace assist::core {

/*!
 * \class RTEvent
 * \brief Represents a real-time scheduling event.
 *
 * This class encapsulates the events triggered by the RTScheduler component
 * during its execution cycle.
 */
class RTEvent {
public:
    RTEvent(double e) : m_ellapsed(e) {}

    inline double getEllapsed() {
        return m_ellapsed;
    }

private:
    double m_ellapsed;
};

/*!
 * \class RTScheduler
 * \brief Real-time scheduler component for managing periodic task execution.
 *
 * The RTScheduler manages periodic task execution in a real-time context by monitoring
 * elapsed time and triggering events. It allows precise control over scheduling behavior
 * and provides warning messages if the execution exceeds the desired time limit.
 */
class RTScheduler : public SimpleTaskNode {
public:
    static const char* getDescription() { return
R"(**RTScheduler** emits periodic events from the Assist scheduler loop.

Set the requested interval in milliseconds and connect the `signal` output to the tasks that should run periodically. Each event includes the measured time since the previous execution.

Timing depends on the host system and the work performed by connected components; this component does not provide hard real-time guarantees.)";
}

    //! Parameter controlling the desired elapsed time between updates, in milliseconds.
    Params<double> d_ellapsed;

    //! Signal output notifying other components about scheduling events.
    SignalOut<RTEvent> d_signal;

    /*!
     * \fn RTScheduler()
     * \brief Constructor for the RTScheduler component.
     *
     * Initializes the scheduler with default parameters and registers it within
     * the global scheduler system.
     */
    RTScheduler()
    : d_ellapsed(_init(25.0, "ellapsed", "Requested interval between events, in milliseconds."))
    , d_signal(_init("signal", "Periodic event output containing the measured elapsed time."))
    {
        // Register this scheduler with the global scheduler helper
        helper::Scheduler::addScheduler(this, "RTScheduler", std::bind(&RTScheduler::execute, this), d_ellapsed.getValue());

        d_ellapsed.add_callback([this](){
            helper::Scheduler::getSchedulingData(this)->m_desiredEllapsedTime = d_ellapsed.getValue();
        });
    }

    //! Destructor: Removes this scheduler from the global scheduler system.
    ~RTScheduler() override {
        helper::Scheduler::removeScheduler(this);
    }

    /**
     * The constructor runs before the scene loader assigns the component name
     * and parent context. Refresh the scheduler label once the complete graph
     * exists so independent clocks do not collapse into one AdvancedTimer row.
     */
    void init() override {
        auto* scheduling = helper::Scheduler::getSchedulingData(this);
        if (!scheduling) return;

        std::vector<std::string> contexts;
        for (auto* context = getContainerContext(); context; context = context->getParent()) {
            const char* name = context->getName();
            if (name && *name) contexts.emplace_back(name);
        }
        std::reverse(contexts.begin(), contexts.end());

        std::string path;
        for (const auto& context : contexts) {
            if (!path.empty()) path += '/';
            path += context;
        }
        if (!path.empty()) path += '/';
        path += getName();
        scheduling->m_name = path.empty() ? "RTScheduler" : std::move(path);
    }

    /*!
     * \fn execute
     * \brief Executes the scheduled task and monitors its performance.
     *
     * This function is called periodically to perform the scheduled task.
     * It calculates the difference between the desired and actual elapsed times
     * and emits a warning if the task execution is significantly slower than expected.
     */
    void execute() {
        // double diff = helper::Scheduler::getSchedulingData(this)->m_ellapsed;
        // auto ell = d_ellapsed.getValue();

        // Calculate percentage difference from the desired elapsed time
        // auto percent = (diff - ell) * 100.0 / ell;

        // Notify linked components about the scheduling event
        d_signal.notify_event(helper::Scheduler::getSchedulingData(this)->m_ellapsed);

        // // Emit a warning if the loop exceeds the desired elapsed time by more than 10%
        // if (percent > 10) {
        //     sout << "Warning: The loop takes " << diff << "ms, which is " << percent
        //          << "% slower than the requested time (" << d_ellapsed.getValue() << "ms)."
        //          << sendl;
        // }
    }

};

} // namespace assist::core
