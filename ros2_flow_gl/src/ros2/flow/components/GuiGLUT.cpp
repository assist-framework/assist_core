#include <unistd.h>


#include <memory>
#include <string.h>
#include <thread>

#include <ros2/flow/components/GuiGLUT.h>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/helper/PluginRepository.h>

namespace ros2::flow::gl {

static std::vector<GuiGLUT *> s_glutGui;

static void _mouse(int button, int state, int x, int y) {
    int WINDOW = glutGetWindow();//glut function

    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->mouse(button,state,x,y);
}

static void _display() {
    int WINDOW = glutGetWindow();//glut function

    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->display();
}

static void _motion(int x, int y) {
    int WINDOW = glutGetWindow();//glut function

    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->motion(x,y);
}

static void _close() {
    int WINDOW = glutGetWindow();//glut function

    if (s_glutGui[WINDOW])
        delete s_glutGui[WINDOW];
}



int GuiGLUT::glutCreateGuiWindow(GuiGLUT * gui) {
    int wid = glutCreateWindow("robot_gui");

    s_glutGui.resize(wid+1);
    s_glutGui[wid] = gui;

//    glutReshapeFunc ( _reshape );
    glutDisplayFunc ( _display );
//        glutIdleFunc ( _idle );
    glutMouseFunc ( _mouse );
    glutMotionFunc ( _motion );
    glutCloseFunc( _close );

    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);

    return wid;
}

int GuiGLUTClass = RegisterObject("GuiGLUT")
.add<GuiGLUT>();

}
