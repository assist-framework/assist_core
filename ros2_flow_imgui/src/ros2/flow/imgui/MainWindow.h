#pragma once

#include <memory>
#include <ros2/flow/gui/FlowContext.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>

namespace ros2::flow::imgui {

// NB: You can use math functions/operators on ImVec2 if you #define IMGUI_DEFINE_MATH_OPERATORS and #include "imgui_internal.h"
// Here we only declare simple +/- operators so others don't leak into the demo code.
static inline ImVec2 operator+(const ImVec2& lhs, const ImVec2& rhs) { return ImVec2(lhs.x + rhs.x, lhs.y + rhs.y); }
static inline ImVec2 operator-(const ImVec2& lhs, const ImVec2& rhs) { return ImVec2(lhs.x - rhs.x, lhs.y - rhs.y); }


class MainWindow {
public:

    friend class Scene;
    friend class Menu;

    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

    static MainWindow * create(FlowContext * fc, bool closeOnQuit);

    void destroy();

    static std::set<MainWindow*> & getWindows();

    virtual ~MainWindow();

    void update();

private:

    MainWindow(FlowContext * fc,bool closeOnQuit);

    GLFWwindow* m_window;
    FlowContext * m_gui_context;
    bool m_closeOnQuit;

    ImVec2 m_splittersize;
    long int m_node_selected;
    bool m_open_context_menu;
    int m_node_hovered_in_list;
    int m_node_hovered_in_scene;

    float m_NODE_SLOT_RADIUS;
    ImVec2 m_NODE_WINDOW_PADDING;

    ImVec2 m_scrolling;

    bool m_show_grid;

};

}

