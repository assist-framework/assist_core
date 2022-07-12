#define GL_GLEXT_PROTOTYPES 1
#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>

#include <ros2/flow/helper/PluginRepository.h>
#include <memory>
#include <string.h>
#include <thread>
#include <iostream>
#include <ros2/flow/helper/Scheduler.h>
#include <GL/freeglut_std.h>
#include <GL/freeglut_ext.h>

namespace ros2::flow::gl {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    static int * flow_plugin;

    char *myargv [1];
    int myargc=1;
    myargv [0]=strdup ("robot_gui");

    glutInit(&myargc, myargv);
//    glutInitWindowSize(640, 480);
//    glutInitDisplayString("rgba depth>=16 double samples");
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);

    glewInit();


    ros2::flow::helper::Scheduler::addScheduler(flow_plugin,
                                                [=]() { glutMainLoopEvent(); },
                                                100);

    ros2::flow::helper::PluginRepository::registerPlugin("ros2_flow_gl");
}

}

