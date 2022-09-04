#pragma once

#include <memory>
#include <ros2/flow/gui/FlowContext.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

namespace ros2::flow::imgui {

class MainWindow {
public:

    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

    typedef std::shared_ptr<MainWindow> SPtr;

    static MainWindow::SPtr create(FlowContext * fc, bool closeOnQuit);

    void destroy();

    static std::vector<MainWindow*> & getWindows();

private:

    MainWindow(FlowContext * fc);

    GLFWwindow* m_window;



};

}
