#include <ros2/flow/imgui/MainWindow.h>
#include <math.h>
#include <iostream>
#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <imgui/backends/imgui_impl_glfw.h>
#include <ros2/flow/helper/Scheduler.h>
#include <GL/gl.h>
#include <ros2/flow/imgui/Scene.h>
#include <ros2/flow/imgui/Menu.h>

namespace ros2::flow::imgui {

MainWindow * MainWindow::create(FlowContext * fc, bool closeOnQuit) {
    static bool imscheduler = false;

    if (!imscheduler) {
        ros2::flow::helper::Scheduler::addScheduler(&imscheduler,[=]() {
            glfwPollEvents();

            for (auto it=MainWindow::getWindows().begin();it!=MainWindow::getWindows().end();it++) {
                (*it)->update();
            }
        },20);


        ros2::flow::helper::Scheduler::addCleanup(&imscheduler,[=]() {
            // Cleanup
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();

            std::set<MainWindow*> windows = MainWindow::getWindows();

            for (auto it=windows.begin();it!=windows.end();it++)
                (*it)->destroy();


            glfwTerminate();
        });

        imscheduler = true;
    }

    MainWindow * mw = new MainWindow(fc,closeOnQuit);
    getWindows().insert(mw);

    return mw;
}

MainWindow::~MainWindow() {
    if (m_window)
        glfwDestroyWindow(m_window);

    getWindows().erase(this);

    if (m_closeOnQuit)
        ros2::flow::helper::Scheduler::stop();
}

MainWindow::MainWindow(FlowContext * fc,bool c)
: m_gui_context(fc)
, m_closeOnQuit(c) {
    m_window = glfwCreateWindow(640, 480, "My Title", NULL, NULL);
    if (!m_window) {
        std::cerr << "Cannot create glfw MainWindow" << std::endl;
        return;
    }

    glfwMakeContextCurrent(m_window);

    const char* glsl_version = "#version 130";
    ImGui_ImplOpenGL3_Init(glsl_version);

    ImGui_ImplGlfw_InitForOpenGL(m_window,false);


    m_splittersize = ImVec2(100, 0);
    m_node_selected = -1;

    m_open_context_menu = false;
    m_node_hovered_in_list = -1;
    m_node_hovered_in_scene = -1;

    m_NODE_SLOT_RADIUS = 4.0f;
    m_NODE_WINDOW_PADDING = ImVec2(8.0f, 8.0f);

    m_scrolling = ImVec2(0.0f, 0.0f);

    m_show_grid = true;
}

void MainWindow::update() {
    if (glfwWindowShouldClose(m_window)) {
        destroy();
        return;
    }

    int display_w, display_h;
    glfwMakeContextCurrent(m_window);
    glfwGetFramebufferSize(m_window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);

    // feed inputs to dear imgui, start new frame
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGuiIO& io = ImGui::GetIO();
    io.WantCaptureMouse = true;


    ImVec2 size(display_w,display_h);
    ImVec2 pos(0,0);

    ImGui::SetNextWindowSize(size);
    ImGui::SetNextWindowPos(pos);
    ImGui::GetStyle().WindowRounding = 0.0f;

    //    ImGui::SetNextWindowSize(ImVec2(700, 600), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Example: Custom Node Graph", 0,  ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        ImGui::End();
        return;
    }

        Menu::draw(this);
        Scene::draw(this,io);

    ImGui::End();

    // Rendering
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwMakeContextCurrent(m_window);
    glfwSwapBuffers(m_window);

}

void MainWindow::destroy() {
    auto it = getWindows().find(this);
    if (it==getWindows().cend()) return;

    bool stop = (*it)->m_closeOnQuit;

    delete *it;

    if (stop) ros2::flow::helper::Scheduler::stop();
}

std::set<MainWindow*> & MainWindow::getWindows() {
    static std::set<MainWindow*> s_windows;
    return s_windows;
}

}
