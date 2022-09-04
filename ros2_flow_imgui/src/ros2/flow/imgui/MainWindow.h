#pragma once

#include <memory>
#include <ros2/flow/gui/FlowContext.h>


namespace ros2::flow::imgui {

class MainWindow {
public:

    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

    typedef std::shared_ptr<MainWindow> SPtr;

    static MainWindow::SPtr create(FlowContext * fc, bool closeOnQuit);

private:



};

}
