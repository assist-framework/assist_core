#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <chrono>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {

class RTEvent : public TaskEvent {
public:

};

/*!
* \class OpenCVRTScheduler
* \brief Real time scheduler component
*/
class RTScheduler : public TaskNode {
public:

    Params<double> d_ellapsed;

//    DataOut<DataRTScheduler> d_signal;
    SignalOut<RTEvent> d_signal;

	/*!
	* \fn OpenCVScheduler()
	* \brief Scheduler constructor
	*/
    RTScheduler()
    : d_ellapsed(initParams(&d_ellapsed, 25.0, "ellapsed", "Number of ms ellapsed between updates"))
    , d_signal(initSignal(&d_signal,"signal","link to scheduling data"))
    {
        helper::Scheduler::addScheduler(this, "RTScheduler", std::bind(&RTScheduler::execute,this),d_ellapsed.getValue());

        installTask("ChangeEllapsed", std::bind(&RTScheduler::changeEllapsed,this,std::placeholders::_1))
        .addInputs(TaskInput_OnModification::create({&d_ellapsed}));
    }

    virtual ~RTScheduler() {
        helper::Scheduler::removeScheduler(this);
	}

    void changeEllapsed(core::TaskEvent * ) {
        helper::Scheduler::getSchedulingData(this)->m_desiredEllapsedTime = d_ellapsed.getValue();
    }

    void execute() {
        double diff = helper::Scheduler::getSchedulingData(this)->m_ellapsed;
        auto ell = d_ellapsed.getValue();

        auto percent = (diff - ell) * 100.0 / ell;

        d_signal.notify_event();

        if (percent > 10)
            sout << "Warning the loop takes " << diff << "ms which is " << percent << "% slower than what it is asked (" << d_ellapsed.getValue() << "ms)" << sendl;

    }

};

}
