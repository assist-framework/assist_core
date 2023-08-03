#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <chrono>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {

/*!
* \class OpenCVRTScheduler
* \brief Real time scheduler component
*/
class DataRTScheduler {
public:

    DataRTScheduler() : n_call(0) {}

    void update() { n_call++; }

    unsigned getNbCall() const { return n_call; }

    friend std::istream& operator>>(std::istream& in, DataRTScheduler& /*t*/) {
        return in;
    }

    friend std::ostream& operator<<(std::ostream& out, const DataRTScheduler& t) {
        out << t.n_call;
        return out;
    }

private:
    unsigned n_call;
};


/*!
* \class OpenCVRTScheduler
* \brief Real time scheduler component
*/
class RTScheduler : public TaskNode {
public:

    DataOut<DataRTScheduler> d_signal;
    Params<double> d_ellapsed;

	/*!
	* \fn OpenCVScheduler()
	* \brief Scheduler constructor
	*/
    RTScheduler()
    : d_signal(initData(&d_signal,"signal","link to scheduling data"))
    , d_ellapsed(initParams(&d_ellapsed, 25.0, "ellapsed", "Number of ms ellapsed between updates"))
    {
        helper::Scheduler::addScheduler(this, "RTScheduler", std::bind(&RTScheduler::execute,this),d_ellapsed.getValue());

        installTask("ChangeEllapsed", std::bind(&RTScheduler::changeEllapsed,this,std::placeholders::_1))
        .addInputs<TaskInput_OnModification>({&d_ellapsed});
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

//        d_scheduler.exec(&RTScheduler::updateScheduler);

//        if (d_scheduler.isConnected()) {
//            d_scheduler.beginEdit()->update();
//            d_scheduler.endEdit();
//        }

        DataRTScheduler & s = d_signal.beginEdit();
        s.update();
        d_signal.endEdit();

        if (percent > 10)
            sout << "Warning the loop takes " << diff << "ms which is " << percent << "% slower than what it is asked (" << d_ellapsed.getValue() << "ms)" << sendl;

    }

};

}
