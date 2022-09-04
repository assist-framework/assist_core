#pragma once

#include <memory>
#include <ros2/flow/imgui/ImScheduler.h>
#include <ros2/flow/imgui/MainWindow.h>
#include <imgui/backends/imgui_impl_opengl3.h>
#include <imgui/backends/imgui_impl_glfw.h>

namespace ros2::flow::imgui {

void ImScheduler::start() {

//    while (!glfwWindowShouldClose(window))
//    {
//        glfwPollEvents();

//        int display_w, display_h;
//        glfwMakeContextCurrent(window);
//        glfwGetFramebufferSize(window, &display_w, &display_h);
//        glViewport(0, 0, display_w, display_h);


////        // first pass
////        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
////        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
////        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // we're not using the stencil buffer now
////        glEnable(GL_DEPTH_TEST);

////        glBindFramebuffer(GL_FRAMEBUFFER, 0);



//        // feed inputs to dear imgui, start new frame
//        ImGui_ImplOpenGL3_NewFrame();
//        ImGui_ImplGlfw_NewFrame();
//        ImGui::NewFrame();

//        ImVec2 size(display_w,display_h);
//        ImVec2 pos(0,0);

//        ImGui::SetNextWindowSize(size);
//        ImGui::SetNextWindowPos(pos);
//        ImGui::GetStyle().WindowRounding = 0.0f;


////        ShowExampleAppCustomNodeGraph(&show_demo_window);



////        glClearColor(0.45f, 0.55f, 0.60f, 1.00f);
////        glClear(GL_COLOR_BUFFER_BIT);

//        // Rendering
//        ImGui::Render();

//        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

//        glfwMakeContextCurrent(window);
//        glfwSwapBuffers(window);
//    }

}

void ImScheduler::stop() {
    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    std::vector<MainWindow*> & windows = MainWindow::getWindows();
    for (unsigned i=0;i<windows.size();i++)
        windows[i]->destroy();


    glfwTerminate();
}

}
