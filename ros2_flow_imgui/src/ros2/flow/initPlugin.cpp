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
    if (!glfwInit())
    {
        std::cerr << "Cannot initialize glfw" << std::endl;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);


    // Setup Dear ImGui context
    // IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.WantCaptureMouse = true;
    io.DisplaySize.x = (float)800;
    io.DisplaySize.y = (float)600;
    io.WantTextInput = true;
    io.WantCaptureKeyboard = true;

    // Setup Platform/Renderer bindings
    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    const char* glsl_version = "#version 130";
    ImGui_ImplOpenGL3_Init(glsl_version);

    glewInit();
}



}

