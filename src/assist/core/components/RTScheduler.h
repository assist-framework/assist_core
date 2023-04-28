#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/helper/Scheduler.h>
#include <chrono>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/TaskNode.h>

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
class RTScheduler : virtual public TaskNode {
public:

    DataLinkOut<DataRTScheduler> d_scheduler; // temporary link to not break previous files
    DataOut<DataRTScheduler> d_signal;
    DataLinkInOut<DataRTScheduler> d_inout;
    Params<double> d_ellapsed;

	/*!
	* \fn OpenCVScheduler()
	* \brief Scheduler constructor
	*/
    RTScheduler()
    : d_scheduler(initLink(&d_scheduler,"scheduler","link to scheduling data"))
    , d_inout(initLink(&d_inout,"inout","link to scheduling data"))
    , d_signal(initData(&d_signal,"signal","link to scheduling data"))
    , d_ellapsed(initParams(&d_ellapsed, 25.0, "ellapsed", "Number of ms ellapsed between updates"))
    {
        helper::Scheduler::addScheduler(this, "RTScheduler", std::bind(&RTScheduler::execute,this),d_ellapsed.getValue());

        d_ellapsed.addCallback([&]() {
            helper::Scheduler::getSchedulingData(this).m_desiredEllapsedTime = d_ellapsed.getValue();
        });
    }

    virtual ~RTScheduler() {
        helper::Scheduler::removeScheduler(this);
	}

    void execute() {
        double diff = helper::Scheduler::getSchedulingData(this).m_ellapsed;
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
