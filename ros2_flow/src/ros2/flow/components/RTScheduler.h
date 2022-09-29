#pragma once

#include <ros2/flow/Node.h>
#include <ros2/flow/helper/Scheduler.h>
#include <chrono>

namespace ros2::flow {

using namespace std::chrono_literals;

/*!
* \class OpenCVRTScheduler
* \brief Real time scheduler component
*/
class RTScheduler : public BaseDataNode {
public:

    Params<double> d_ellapsed;

	/*!
	* \fn OpenCVScheduler()
	* \brief Scheduler constructor
	*/
    RTScheduler()
    : d_ellapsed(initParams(&d_ellapsed, 25.0, "ellapsed", "Number of ms ellapsed between updates")) {
//        d_scheduler.setOption(flow::DataOption::OUT|flow::DataOption::NO_SAVE);

        helper::Scheduler::addScheduler(this,std::bind(&RTScheduler::update,this),d_ellapsed.getValue());

        d_ellapsed.addCallback([=]() {
            helper::Scheduler::getSchedulingData(this).m_desiredEllapsedTime = d_ellapsed.getValue();
        });
    }

    virtual ~RTScheduler() {
        helper::Scheduler::removeScheduler(this);
    }

    void update() {
        double diff = helper::Scheduler::getSchedulingData(this).m_ellapsed;
        auto ell = d_ellapsed.getValue();

        notifyEdit();

        auto percent = (diff - ell) * 100.0 / ell;

        if (percent > 10)
            sout << "Warning the loop takes " << diff << "ms which is " << percent << "% slower than what it is asked (" << d_ellapsed.getValue() << "ms)" << sendl;
    }

};


class TestRT : public TaskNode {
public:

    DataLinkIn<RTScheduler> d_link_in;
    DataLinkIn<RTScheduler> d_link_in2;
    DataLinkOut<RTScheduler> d_link_out;

    TestRT()
    : d_link_in(initLink(&d_link_in,"rt1","rtScheduler"))
    , d_link_in2(initLink(&d_link_in2,"rt2","rtScheduler"))
    , d_link_out(initLink(&d_link_out,"out","rtScheduler"))
    {
//        d_link.addOption(REQUIRED|EXEC);
    }

    void execute() override {
        std::cout << "I'm executing " << std::endl;
    }


};


}
