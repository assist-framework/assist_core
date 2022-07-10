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

static void _reshape(int w, int h) {
    int WINDOW = glutGetWindow();//glut function

    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->reshape(w,h);
}

static void _motion(int x, int y) {
    int WINDOW = glutGetWindow();//glut function

    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->motion(x,y);
}



//    void addRobot(std::shared_ptr<Robot> r) {
//        m_robots.push_back(r);
//        m_BBox.include(r->computeBBox());
//    }


//    unsigned getWidth() {
//        return m_window_width;
//    }

//    unsigned getHeight() {
//        return m_window_height;
//    }

//    void rotateCamera(int dx,int dy) {
//        Eigen::Vector3d vx = m_camera_direction.cross(Eigen::Vector3d(0,1,0));
//        Eigen::Vector3d vy = vx.cross(m_camera_direction);
//        vx.normalize();
//        vy.normalize();
//        m_camera_direction += (vx*dx + vy*dy)*0.005;
//        m_camera_direction.normalize();
//    }

//    void translateCamera(int dx,int dy) {
//        Eigen::Vector3d vx = m_camera_direction.cross(Eigen::Vector3d(0,1,0));
//        Eigen::Vector3d vy = vx.cross(m_camera_direction);
//        vx.normalize();
//        vy.normalize();

//        m_camera_lookat += (vx*dx + vy*dy)*(m_camera_distance*0.001);
//    }

//    void zoomCamera(int /*dx*/,int dy) {
//        Eigen::Vector3d vx = m_camera_direction.cross(Eigen::Vector3d(0,1,0));
//        Eigen::Vector3d vy = vx.cross(m_camera_direction);
//        vx.normalize();
//        vy.normalize();

//        m_camera_distance *= pow(0.99,dy);
//    }

//    void motion(int x, int y) {
//        int dx = x - m_mouse_x;
//        int dy = y - m_mouse_y;

//        m_mouse_x = x;
//        m_mouse_y = y;

//        if (m_camera_mode == 0) rotateCamera(dx,dy);
//        else if (m_camera_mode == 1) translateCamera(dx,dy);
//        else if (m_camera_mode == 2) zoomCamera(dx,dy);
//    }

//    void mouse(int button, int state, int x, int y) {

//    }



//    void display() {
//
//    }



//    void reshape(int w, int h) {

//    }





//private:
//    Eigen::Vector3d m_camera_position;
//    Eigen::Vector3d m_camera_lookat;
//    Eigen::Vector3d m_camera_direction;
//    double m_camera_distance;
//    int m_mouse_x;
//    int m_mouse_y;
//    int m_camera_mode;
//    int m_window_width = 800;
//    int m_window_height = 600;
//    Eigen::Vector3d m_light0_position;
//    Eigen::Vector3d m_light1_position;
//    BBox m_BBox;
//    std::vector<std::shared_ptr<Robot> > m_robots;
//};


//static robot::Gui s_gui;




GuiGLUT::GuiGLUT()
: d_show(initData(&d_show, true, "show", "Show"))
, d_camera(initData(&d_camera, "camera", "Camera"))
, d_params(initData(&d_params, "vparams", "DisplayFlags"))
, d_visuals(initData(&d_visuals, "visuals", "Visuals")) {

    int wid = glutCreateWindow("robot_gui");

    s_glutGui.resize(wid+1);
    s_glutGui[wid] = this;

    glutReshapeFunc ( _reshape );
    glutDisplayFunc ( _display );
//        glutIdleFunc ( _idle );
    glutMouseFunc ( _mouse );
    glutMotionFunc ( _motion );

    glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);

//    glutMainLoopEvent();
/*    if (s_glutThread==NULL) {
        s_glutThread = */
//    new std::thread([=](){
//        glutMainLoop();
//    });

    for (auto it=m_visuals.cbegin();it!=m_visuals.cend();it++)
        it->second->initVisual();

    initVisual();
}

int GuiGLUTClass = RegisterObject("GuiGLUT")
.add<GuiGLUT>();

}
