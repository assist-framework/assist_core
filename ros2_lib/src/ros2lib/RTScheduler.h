#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/objectmodel/DataCallback.h>
#include <ros2lib/Node.h>
#include <thread>
#include <chrono>

namespace sofa::ros2lib {

using namespace std::chrono_literals;

/*!
* \class OpenCVRTScheduler
* \brief Real time scheduler component
*/
class RTScheduler : public sofa::core::objectmodel::BaseObject {
public:

    SOFA_CLASS(RTScheduler,sofa::core::objectmodel::BaseObject);

    sofa::Data<unsigned> d_scheduler;
    sofa::Data<double> d_ellapsed;
    sofa::core::objectmodel::DataCallback c_ellapsed;

	/*!
	* \fn OpenCVScheduler()
	* \brief Scheduler constructor
	*/
    RTScheduler()
    : d_scheduler(initData(&d_scheduler, "scheduler", "Scheduler notifier for streamers",sofa::core::objectmodel::OUT))
    , d_ellapsed(initData(&d_ellapsed, 25.0, "ellapsed", "Number of ms ellapsed between updates")) {
        c_ellapsed.addInput(&d_ellapsed);
        c_ellapsed.addCallback(std::bind(&RTScheduler::chronoStart,this));
    }

    virtual ~RTScheduler() {
        m_update_timer.reset();
    }

    void init() {
        chronoStart();
    }

    void chronoStart() {
        std::chrono::duration<double, std::milli> duration(d_ellapsed.getValue());
        if (m_update_timer) m_update_timer.reset();
        m_update_timer = ros2lib::getRos2Node()->create_wall_timer(duration,[=]() {
            (*d_scheduler.beginEdit())++;
            d_scheduler.endEdit();
        });
	}

protected:
    rclcpp::TimerBase::SharedPtr m_update_timer;
};

}
