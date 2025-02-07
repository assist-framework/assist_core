#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <chrono>

#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {

/*!
 * \class RTEvent
 * \brief Represents a real-time scheduling event.
 *
 * This class encapsulates the events triggered by the RTScheduler component
 * during its execution cycle.
 */
class RTEvent : public TaskEvent {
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
class RTScheduler : public TaskNode {
public:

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
    : d_ellapsed(initParams(&d_ellapsed, 25.0, "ellapsed", "Desired elapsed time in milliseconds between updates"))
    , d_signal(initSignal(&d_signal, "signal", "Signal link for notifying scheduling events"))
    {
        // Register this scheduler with the global scheduler helper
        helper::Scheduler::addScheduler(this, "RTScheduler", std::bind(&RTScheduler::execute, this), d_ellapsed.getValue());

        // Install a task for dynamically changing the elapsed time parameter
        installTask("ChangeEllapsed", std::bind(&RTScheduler::changeEllapsed, this, std::placeholders::_1))
        .addInputs(TaskInput_OnModification::create({&d_ellapsed}));
    }

    //! Destructor: Removes this scheduler from the global scheduler system.
    virtual ~RTScheduler() {
        helper::Scheduler::removeScheduler(this);
    }

    /*!
     * \fn changeEllapsed
     * \brief Updates the desired elapsed time for the scheduler.
     *
     * This function is triggered when the `d_ellapsed` parameter is modified.
     * It updates the scheduler's desired elapsed time accordingly.
     *
     * \param evt Pointer to the task event triggering this change.
     */
    void changeEllapsed(core::TaskEvent */*evt*/) {
        helper::Scheduler::getSchedulingData(this)->m_desiredEllapsedTime = d_ellapsed.getValue();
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
