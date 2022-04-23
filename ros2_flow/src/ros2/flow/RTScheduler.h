#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/DataCallback.h>
#include <thread>
#include <chrono>
#include <ros2/flow/helper/Scheduler.h>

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
//    DataCallback c_ellapsed;

	/*!
	* \fn OpenCVScheduler()
	* \brief Scheduler constructor
	*/
    RTScheduler()
    : d_scheduler(initData(&d_scheduler, "scheduler", "Scheduler notifier for streamers"))
    , d_ellapsed(initData(&d_ellapsed, 25.0, "ellapsed", "Number of ms ellapsed between updates")) {
        d_scheduler.setOption(flow::DataOption::OUT);

//        c_ellapsed.addInput(&d_ellapsed);
//        c_ellapsed.addCallback(std::bind(&RTScheduler::chronoStart,this));
    }

    virtual ~RTScheduler() {
        flow::helper::Scheduler::removeCallback(m_schedulerId);
    }

    void init() {
        chronoStart();
        m_update_timer = clock();
        m_schedulerId = flow::helper::Scheduler::addCallback(std::bind(&RTScheduler::chronoStart,this));
    }

    void chronoStart() {
//        std::chrono::duration<double, std::milli> duration(d_ellapsed.getValue());

        auto now = clock();
        auto diff = (now - m_update_timer) / 1000.0;
        auto ell = d_ellapsed.getValue();

        if (diff > ell) {
            (*d_scheduler.beginEdit())++;
            d_scheduler.endEdit();

            auto percent = (diff - ell) * 100.0 / ell;

            if (percent > 10)
                sout << "Warning the loop takes " << diff << "ms which is " << percent << "% slower than what it is asked (" << d_ellapsed.getValue() << "ms)" << sendl;

            m_update_timer = now;
        }
	}

protected:
    clock_t m_update_timer;
    long m_schedulerId;
};

}
