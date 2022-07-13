#pragma once

#include <GL/glew.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glut.h>
#include <GL/freeglut_std.h>
#include <GL/freeglut_ext.h>

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/gl/VisualModel.h>
#include <ros2/flow/gl/VisualFactory.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/data/DataCamera.h>
#include <ros2/flow/type/vector.h>
#include <set>
#include <ros2/flow/data/DataListObject.h>

#if !defined(GLUT_WHEEL_UP)
#  define GLUT_WHEEL_UP   3
#  define GLUT_WHEEL_DOWN 4
#endif

namespace ros2::flow::gl {

class GuiGLUT : public ros2::flow::BaseObject {
public:

    Data<bool> d_show;
    Data<Camera> d_camera;    
    DataCallback c_hidecallback;

    GuiGLUT()
    : d_show(initData(&d_show, true, "show", "Show"))
    , d_camera(initData(&d_camera, "camera", "Camera")) {
        d_camera.setOption(DataOption::IN);

        c_hidecallback.addInput(&d_show);
        c_hidecallback.addCallback([=]() {
            if (d_show.getValue()) glutShowWindow();
            else glutHideWindow();
        });

        m_wid = glutCreateGuiWindow(this);
   }

    virtual ~GuiGLUT() {
//        ros2::flow::helper::Scheduler::removeScheduler(this);
        glutDestroyWindow(m_wid);
    }

    void initVisual() {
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

    void display() {
        glClear ( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

        d_camera.getValue().draw();

        glutSwapBuffers();

        glutPostRedisplay();
    }

    void mouse(int button, int state, int x, int y) {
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

    void motion(int x, int y) {
        auto camera = d_camera.beginEdit();
        camera->mouseMoveEvent(x,y);
        d_camera.endEdit();
    }

private:
    static int glutCreateGuiWindow(GuiGLUT*);
    int m_wid;
};

}
