#define GL_GLEXT_PROTOTYPES 1
#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <ros2/flow/helper/PluginRepository.h>
#include <memory>
#include <string.h>
#include <thread>
#include <iostream>
#include <ros2/flow/helper/Scheduler.h>


#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
//#include <glad/gl.h>
#include <imgui/imgui.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <imgui/backends/imgui_impl_glfw.h>

#include <GL/glew.h>
#include <GL/gl.h>

namespace ros2::flow::gl {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    static int * flow_plugin;

    glewInit();

//    ros2::flow::helper::Scheduler::addScheduler(flow_plugin,
//                                                [=]() { glutMainLoopEvent(); },
//                                                100);











    if (!glfwInit())
    {
        std::cerr << "Cannot initialize glfw" << std::endl;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    GLFWwindow* window = glfwCreateWindow(640, 480, "My Title", NULL, NULL);
    if (!window)
    {
        // Window or context creation failed
    }

    glfwMakeContextCurrent(window);


////    // Setup Dear ImGui context
//    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.WantCaptureMouse = true;
    io.DisplaySize.x = (float)800;
    io.DisplaySize.y = (float)600;
    io.WantTextInput = true;
    io.WantCaptureKeyboard = true;

    //    // Setup Platform/Renderer bindings
//    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    const char* glsl_version = "#version 130";
    ImGui_ImplOpenGL3_Init(glsl_version);
    ImGui_ImplGlfw_InitForOpenGL(window,false);

    bool show_demo_window = true;
//    bool show_another_window = false;
//    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);

    glewInit();

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        int display_w, display_h;
        glfwMakeContextCurrent(window);
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);


//        // first pass
//        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
//        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
//        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // we're not using the stencil buffer now
//        glEnable(GL_DEPTH_TEST);

//        glBindFramebuffer(GL_FRAMEBUFFER, 0);



        // feed inputs to dear imgui, start new frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImVec2 size(display_w,display_h);
        ImVec2 pos(0,0);

        ImGui::SetNextWindowSize(size);
        ImGui::SetNextWindowPos(pos);
        ImGui::GetStyle().WindowRounding = 0.0f;


//        ShowExampleAppCustomNodeGraph(&show_demo_window);



//        glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
//        glClear(GL_COLOR_BUFFER_BIT);

        // Rendering
        ImGui::Render();

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwMakeContextCurrent(window);
        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);

//    ros2::flow::helper::Scheduler::start();
    std::cout << "End main thread..." << std::endl;

    glfwTerminate();

}



}

