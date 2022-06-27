#include <unistd.h>

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>
#include <GL/freeglut_std.h>
#include <GL/freeglut_ext.h>
#include <memory>
#include <string.h>
#include <thread>

#include <ros2/flow/components/GuiGLUT.h>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/helper/PluginRepository.h>

namespace ros2::flow::gl {


static std::vector<GuiGLUT *> s_glutGui;

template<int WINDOW>
static void _mouse(int button, int state, int x, int y) {
    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->mouse(button,state,x,y);
}

template<int WINDOW>
static void _display() {
    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->display();
}

template<int WINDOW>
static void _reshape(int w, int h) {
    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->reshape(w,h);
}

template<int WINDOW>
static void _motion(int x, int y) {
    if (s_glutGui[WINDOW])
        s_glutGui[WINDOW]->motion(x,y);
}


static void (* _reshapeFunc(int wid))(int,int) {
    if (wid==0) return _reshape<0>;
    else if (wid==1) return _reshape<1>;
    else if (wid==2) return _reshape<2>;
    else if (wid==3) return _reshape<3>;
    else if (wid==4) return _reshape<4>;
    return NULL;
}

static void (* _motionFunc(int wid))(int,int) {
    if (wid==0) return _motion<0>;
    else if (wid==1) return _motion<1>;
    else if (wid==2) return _motion<2>;
    else if (wid==3) return _motion<3>;
    else if (wid==4) return _motion<4>;
    return NULL;
}

static void (* _mouseFunc(int wid))(int,int,int,int) {
    if (wid==0) return _mouse<0>;
    else if (wid==1) return _mouse<1>;
    else if (wid==2) return _mouse<2>;
    else if (wid==3) return _mouse<3>;
    else if (wid==4) return _mouse<4>;
    return NULL;
}

static void (* _displayFunc(int wid))() {
    if (wid==0) return _display<0>;
    else if (wid==1) return _display<1>;
    else if (wid==2) return _display<2>;
    else if (wid==3) return _display<3>;
    else if (wid==4) return _display<4>;
    return NULL;
}

#if !defined(GLUT_WHEEL_UP)
#  define GLUT_WHEEL_UP   3
#  define GLUT_WHEEL_DOWN 4
#endif


//    void addRobot(std::shared_ptr<Robot> r) {
//        m_robots.push_back(r);
//        m_BBox.include(r->computeBBox());
//    }

void GuiGLUT::initVisual() {
////    Vector3 min = m_BBox.minBBox;// = box.getMinBBox();
////    Vector3 max = m_BBox.maxBBox;// = box.getMaxBBox();

////    double simulation_size = (max-min).norm();
////    Eigen::Vector3d simulation_center = (min + max) * 0.5f;

////    Vector3 light0_position = simulation_center + Eigen::Vector3d(0.0f,2.0f,0.0f)*simulation_size;
////    Vector3 light1_position = simulation_center + Eigen::Vector3d(3.0f,-0.5f,-1.0f)*simulation_size;

//    Vector4 light_ambient(0.2f, 0.2f, 0.2f, 1.0f);
//    Vector4 light0_color(0.75f, 0.75f, 0.9f, 1.0f);
//    Vector4 light1_color(0.4f, 0.4f ,0.4f ,1.0f);

//    GLfloat    vzero[4] = {0, 0, 0, 0};
//    GLfloat    vone[4] = {1, 1, 1, 1};

//    GLfloat    light_ambient_ptr[4] = {(GLfloat) light_ambient[0],(GLfloat)  light_ambient[1],(GLfloat)  light_ambient[2],(GLfloat) light_ambient[3]};
//    GLfloat    light0_color_ptr[4] = {(GLfloat) light0_color[0],(GLfloat)  light0_color[1],(GLfloat)  light0_color[2],(GLfloat) light0_color[3]};
////    GLfloat    light0_position_ptr[4] = {(GLfloat) m_light0_position[0],(GLfloat)  m_light0_position[1],(GLfloat)  m_light0_position[2],(GLfloat) 1.0};

//    GLfloat    light1_color_ptr[4] = {(GLfloat) light1_color[0],(GLfloat)  light1_color[1],(GLfloat)  light1_color[2],(GLfloat) light1_color[3]};
////    GLfloat    light1_position_ptr[4] = {(GLfloat) m_light1_position[0],(GLfloat)  m_light1_position[1],(GLfloat)  m_light1_position[2],(GLfloat) 1.0};

//    // Set light model
//    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_FALSE);
//    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
//    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, light_ambient_ptr);

//    // Setup 'light 0'
//    glEnable(GL_LIGHT0);
//    glLightfv(GL_LIGHT0, GL_AMBIENT, vzero);
//    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_color_ptr);
//    glLightfv(GL_LIGHT0, GL_SPECULAR, light0_color_ptr);
////    glLightfv(GL_LIGHT0, GL_POSITION, light0_position_ptr);

//    // Setup 'light 1'
//    glEnable(GL_LIGHT1);
//    glLightfv(GL_LIGHT1, GL_AMBIENT, vzero);
//    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_color_ptr);
//    glLightfv(GL_LIGHT1, GL_SPECULAR, light1_color_ptr);
////    glLightfv(GL_LIGHT1, GL_POSITION, light1_position_ptr);

//    // Enable color tracking
//    glMaterialfv(GL_FRONT, GL_AMBIENT, vone);
//    glMaterialfv(GL_FRONT, GL_DIFFUSE, vone);
//    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
//    glEnable(GL_COLOR_MATERIAL);
//    glShadeModel(GL_SMOOTH);

//    // disable specular
//    //glMaterialfv(GL_FRONT, GL_SPECULAR, vzero);
//    glMaterialfv(GL_FRONT, GL_SPECULAR, vone);
//    glMateriali(GL_FRONT, GL_SHININESS, 100);

//    glEnableClientState(GL_VERTEX_ARRAY);
//    //glDisableClientState(GL_NORMAL_ARRAY);

////    m_camera_lookat = simulation_center;
////    m_camera_lookat[2] += simulation_size*0.1f;
////    m_camera_distance = simulation_size*1.2f;
////    m_camera_direction = Eigen::Vector3d(1.0f,0.25f,1.0f);
////    m_camera_direction.normalize();
////    m_camera_position = simulation_center + m_camera_direction * m_camera_distance;

//    glDepthFunc(GL_LEQUAL);
//    glClearDepth(1);
//    glEnable(GL_DEPTH_TEST);
//    //glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
//    glEnable(GL_LINE_SMOOTH);
//    glEnable(GL_POINT_SMOOTH);

//    // Enable color tracking
//    glMaterialfv(GL_FRONT, GL_AMBIENT, vone);
//    glMaterialfv(GL_FRONT, GL_DIFFUSE, vone);
//    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
//    glEnable(GL_COLOR_MATERIAL);
//    glShadeModel(GL_SMOOTH);

//    // disable specular
//    //glMaterialfv(GL_FRONT, GL_SPECULAR, vzero);
//    glMaterialfv(GL_FRONT, GL_SPECULAR, vone);
//    glMateriali(GL_FRONT, GL_SHININESS, 100);

//    glEnableClientState(GL_VERTEX_ARRAY);












    glewInit();

    glEnableClientState(GL_VERTEX_ARRAY);

    glMatrixMode   ( GL_MODELVIEW );  // Select The Model View Matrix
    glLoadIdentity ( );    // Reset The Model View Matrix

    glClearColor (0,0,0,0);

    Vector4 light_ambient(0.2, 0.2, 0.2, 1.0);
    Vector4 light0_color(0.75, 0.75, 0.9, 1.0);
    Vector4 light1_color(0.4, 0.4 ,0.4 ,1.0);

    glDepthFunc(GL_LEQUAL);
    glClearDepth(1);
    glEnable(GL_DEPTH_TEST);
    //glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
    glEnable(GL_LINE_SMOOTH);
    glEnable(GL_POINT_SMOOTH);


    GLfloat    vzero[4] = {0, 0, 0, 0};
    GLfloat    vone[4] = {1, 1, 1, 1};

    GLfloat    light_ambient_ptr[4] = {(GLfloat) light_ambient[0],(GLfloat)  light_ambient[1],(GLfloat)  light_ambient[2],(GLfloat) light_ambient[3]};
    GLfloat    light0_color_ptr[4] = {(GLfloat) light0_color[0],(GLfloat)  light0_color[1],(GLfloat)  light0_color[2],(GLfloat) light0_color[3]};
//    GLfloat    light0_position_ptr[4] = {(GLfloat) light0_position[0],(GLfloat)  light0_position[1],(GLfloat)  light0_position[2],(GLfloat) 1.0};

    GLfloat    light1_color_ptr[4] = {(GLfloat) light1_color[0],(GLfloat)  light1_color[1],(GLfloat)  light1_color[2],(GLfloat) light1_color[3]};
//    GLfloat    light1_position_ptr[4] = {(GLfloat) light1_position[0],(GLfloat)  light1_position[1],(GLfloat)  light1_position[2],(GLfloat) 1.0};

    // Set light model
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_FALSE);
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, light_ambient_ptr);

    // Setup 'light 0'
    glEnable(GL_LIGHT0);
    glLightfv(GL_LIGHT0, GL_AMBIENT, vzero);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_color_ptr);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0_color_ptr);
//    glLightfv(GL_LIGHT0, GL_POSITION, light0_position_ptr);

    // Setup 'light 1'
    glEnable(GL_LIGHT1);
    glLightfv(GL_LIGHT1, GL_AMBIENT, vzero);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_color_ptr);
    glLightfv(GL_LIGHT1, GL_SPECULAR, light1_color_ptr);
//    glLightfv(GL_LIGHT1, GL_POSITION, light1_position_ptr);

    // Enable color tracking
    glMaterialfv(GL_FRONT, GL_AMBIENT, vone);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, vone);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_COLOR_MATERIAL);
    glShadeModel(GL_SMOOTH);

    // disable specular
    //glMaterialfv(GL_FRONT, GL_SPECULAR, vzero);
    glMaterialfv(GL_FRONT, GL_SPECULAR, vone);
    glMateriali(GL_FRONT, GL_SHININESS, 100);

    glEnableClientState(GL_VERTEX_ARRAY);
    //glDisableClientState(GL_NORMAL_ARRAY);
}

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





void GuiGLUT::display() {
    flow::gl::BoundingBox bbox;
    for (auto it = m_visuals.begin();it != m_visuals.end();it++) {
        it->second->computeBBox(&bbox);
    }

    if (bbox.norm() > 1.2 * d_camera.getValue().getSimulationSize()) {
        d_camera.beginEdit()->resetCamera(bbox);
        reshape(m_window_width,m_window_height);
    }

    glClear ( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

    glViewport(0, 0, m_window_width, m_window_height);
    glMatrixMode   ( GL_PROJECTION );  // Select The Projection Matrix
    glLoadIdentity ( );                // Reset The Projection Matrix
    gluPerspective ( 40, (GLdouble)m_window_width / (GLdouble)m_window_height, 0.001*d_camera.getValue().getSimulationSize(), 100.0*d_camera.getValue().getSimulationSize() );

    d_camera.getValue().draw(&d_params.getValue());
    for (auto it=m_visuals.cbegin();it!=m_visuals.cend();it++)
        it->second->draw(&d_params.getValue());

    glutSwapBuffers();

    glutPostRedisplay();
}

void GuiGLUT::mouse(int button, int state, int x, int y) {
    auto camera = d_camera.beginEdit();

    if (state == GLUT_UP) camera->mouseReleased();
    else {
        switch(button) {
            case GLUT_LEFT_BUTTON :
                if (state == GLUT_DOWN) camera->mouseLeftPressed(x,y);
                break;
            case GLUT_RIGHT_BUTTON :
                if (state == GLUT_DOWN) camera->mouseRightPressed(x,y);
                break;
            case GLUT_WHEEL_UP :
                camera->wheelEvent(10);
                break;
            case GLUT_WHEEL_DOWN :
                camera->wheelEvent(-10);
                break;
        }
    }

    d_camera.endEdit();
}

void GuiGLUT::motion(int x, int y) {
    auto camera = d_camera.beginEdit();
    camera->mouseMoveEvent(x,y);
    d_camera.endEdit();
}

void GuiGLUT::reshape(int w, int h) {
//    double simulation_size = d_camera.getValue().getSimulationSize();

    m_window_width = w;
    m_window_height = h;


}

void GuiGLUT::update() {
    glutMainLoopEvent();
}
GuiGLUT::GuiGLUT()
: d_show(initData(&d_show, true, "show", "Show"))
, d_camera(initData(&d_camera, "camera", "Camera"))
, d_params(initData(&d_params, "vparams", "DisplayFlags"))
, d_visuals(initData(&d_visuals, "visuals", "Visuals")) {

    ros2::flow::helper::Scheduler::executeAsync([=]() {
        int wid = glutCreateWindow("robot_gui");

        s_glutGui.resize(wid+1);
        s_glutGui[wid] = this;

        glutReshapeFunc ( _reshapeFunc(wid) );
        glutDisplayFunc ( _displayFunc(wid) );
    //        glutIdleFunc ( _idle );
        glutMouseFunc ( _mouseFunc(wid) );
        glutMotionFunc ( _motionFunc(wid) );

        glutSetOption(GLUT_ACTION_ON_WINDOW_CLOSE, GLUT_ACTION_CONTINUE_EXECUTION);


    //    glutMainLoopEvent();
    /*    if (s_glutThread==NULL) {
            s_glutThread = */
    //    new std::thread([=](){
    //        glutMainLoop();
    //    });

        for (auto it=m_visuals.cbegin();it!=m_visuals.cend();it++)
            it->second->initVisual();

        s_glutGui[wid]->initVisual();
    });


    ros2::flow::helper::Scheduler::addScheduler(this,
                                                std::bind(&GuiGLUT::update,this),
                                                100);

}

int GuiGLUTClass = RegisterObject("GuiGLUT")
.add<GuiGLUT>();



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
