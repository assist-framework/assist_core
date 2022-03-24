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
    sofa::Data<double> d_fps;
    sofa::core::objectmodel::DataCallback c_fps;

	/*!
	* \fn OpenCVScheduler()
	* \brief Scheduler constructor
	*/
    RTScheduler()
    : d_scheduler(initData(&d_scheduler, "scheduler", "Scheduler notifier for streamers"))
    , d_fps(initData(&d_fps, 25.0, "fps", "Number of update per second")) {
        c_fps.addInput(&d_fps);
        c_fps.addCallback(std::bind(&RTScheduler::chronoStart,this));
    }

    virtual ~RTScheduler() {
        m_update_timer.reset();
    }

    void init() {
        chronoStart();
    }

    void chronoStart() {
        std::chrono::duration<double, std::milli> duration(d_fps.getValue());
        if (m_update_timer) m_update_timer.reset();
        m_update_timer = ros2lib::getRos2Node()->create_wall_timer(duration,[=]() {
            d_scheduler.beginEdit();
            d_scheduler.endEdit();
        });
	}

protected:
    rclcpp::TimerBase::SharedPtr m_update_timer;
};

}
