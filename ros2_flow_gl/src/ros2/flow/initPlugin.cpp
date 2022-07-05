#include <ros2/flow/helper/PluginRepository.h>
#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>
#include <memory>
#include <string.h>
#include <thread>

namespace ros2::flow::gl {

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    char *myargv [1];
    int myargc=1;
    myargv [0]=strdup ("robot_gui");

    glutInit(&myargc, myargv);
    glutInitWindowSize(640, 480);
    glutInitDisplayString("rgba depth>=16 double samples");

    ros2::flow::helper::PluginRepository::registerPlugin("ros2_flow_gl");
}

}

