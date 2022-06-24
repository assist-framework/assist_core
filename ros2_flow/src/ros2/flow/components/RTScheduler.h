#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/helper/Scheduler.h>
#include <chrono>

namespace ros2::flow {

using namespace std::chrono_literals;

/*!
* \class OpenCVRTScheduler
* \brief Real time scheduler component
*/
class RTScheduler : public flow::BaseObject {
public:

    Data<unsigned> d_scheduler;
    Data<double> d_ellapsed;
    DataCallback c_ellapsed;

	/*!
	* \fn OpenCVScheduler()
	* \brief Scheduler constructor
	*/
    RTScheduler()
    : d_scheduler(initData(&d_scheduler, "scheduler", "Scheduler notifier for streamers"))
    , d_ellapsed(initData(&d_ellapsed, 25.0, "ellapsed", "Number of ms ellapsed between updates")) {
        d_scheduler.setOption(flow::DataOption::OUT|flow::DataOption::NO_SAVE);


        helper::Scheduler::addScheduler(this,std::bind(&RTScheduler::update,this),d_ellapsed.getValue());

        c_ellapsed.addInput(&d_ellapsed);
        c_ellapsed.addCallback([=]() {
            helper::Scheduler::getSchedulingData(this).m_desiredEllapsedTime = d_ellapsed.getValue();
        });

        this->d_printLog.setValue(false);
    }

    virtual ~RTScheduler() {
//        std::cout << "DELETE" << std::endl;
        helper::Scheduler::removeScheduler(this);
    }

    void update() {
        double diff = helper::Scheduler::getSchedulingData(this).m_ellapsed;
        auto ell = d_ellapsed.getValue();

        (*d_scheduler.beginEdit())++;
        d_scheduler.endEdit();

        auto percent = (diff - ell) * 100.0 / ell;

        if (percent > 10)
            sout << "Warning the loop takes " << diff << "ms which is " << percent << "% slower than what it is asked (" << d_ellapsed.getValue() << "ms)" << sendl;
    }

};

}
