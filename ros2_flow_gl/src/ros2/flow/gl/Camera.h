#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/gl/VisualParams.h>
#include <ros2/flow/type/BoundingBox.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/type/Quat.h>

#include <ros2/flow/gl/VisualModel.h>
#include <GL/glu.h>

#include <ros2/flow/data/DataCallback.h>

namespace ros2::flow::gl {

class Camera {
public:

    Camera() {
        m_mouse_x = 0;
        m_mouse_y = 0;
        m_camera_mode = 0;
        m_simulation_size = 0;
    }

    friend std::istream& operator >> ( std::istream& in, Camera & ) { return in; }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const Camera & c) {
        out << "Camera : " << c.m_simulation_size << " D=" << c.m_distance << " q=" << c.m_orientation << " l=" << c.m_lookAt << std::endl;
        return out;
    }

//    void updateBBox(BoundingBox & sceneBBox) {
//        if (sceneBBox.norm()>m_simulation_size*1.2) resetCamera(sceneBBox);
//    }

    void resetCamera(BoundingBox & sceneBBox) {
        m_simulation_size = sceneBBox.norm();

        m_lookAt = Vector3(sceneBBox.minBBoxPtr()[0] + sceneBBox.maxBBoxPtr()[0],
                           sceneBBox.minBBoxPtr()[1] + sceneBBox.maxBBoxPtr()[1],
                           sceneBBox.minBBoxPtr()[2] + sceneBBox.maxBBoxPtr()[2]) * 0.5f;

        m_distance = m_simulation_size*1.2f;
        m_orientation = Quat::identity();
    }

    double getSimulationSize() const {
        return m_simulation_size;
    }

    void draw(const VisualParams * /*flag*/) const {


        Vector3 Y=m_orientation.rotate(Vector3(0,1,0));
        Vector3 Z=m_orientation.rotate(Vector3(0,0,-1));

        Vector3 camera_position = m_lookAt + Z * m_distance;
        Vector3 camera_lookAt = m_lookAt;

        glMatrixMode   ( GL_MODELVIEW );  // Select The Model View Matrix
        glLoadIdentity ( );               // Reset The Model View Matrix
        gluLookAt(camera_position[0], camera_position[1], camera_position[2],
                  camera_lookAt[0], camera_lookAt[1], camera_lookAt[2],
                  Y[0], Y[1], Y[2]);
    }

    void mouseLeftPressed(int x, int y) {
        m_mouse_x = x;
        m_mouse_y = y;
        m_camera_mode = 1;
    }

    void mouseRightPressed(int x, int y) {
        m_mouse_x = x;
        m_mouse_y = y;
        m_camera_mode = 2;
    }

    void mouseReleased() {
        m_camera_mode = 0;
    }

    void wheelEvent ( double delta ) {
        m_camera_mode = 0;
        zoomCamera(delta);
    }

    void mouseMoveEvent(int x, int y) {
        int dx = x - m_mouse_x;
        int dy = y - m_mouse_y;

        m_mouse_x = x;
        m_mouse_y = y;

        if (m_camera_mode == 1) rotateCamera(dx,dy);
        else if (m_camera_mode == 2) translateCamera(dx,dy);
        else if (m_camera_mode == 3) zoomCamera(dy);
    }

    void rotateCamera(int dx,int dy) {
        Quat qx = Quat(Vector3(0,1,0),dx*-0.005);
        Quat qy = Quat(Vector3(1,0,0),dy*0.005);

        m_orientation = m_orientation * qx*qy;
    }

    void translateCamera(int dx,int dy) {
        Vector3 X=m_orientation.rotate(Vector3(1,0,0))*0.001*m_simulation_size;
        Vector3 Y=m_orientation.rotate(Vector3(0,1,0))*0.001*m_simulation_size;

        m_lookAt = m_lookAt + X*dx + Y*dy;
    }

    void zoomCamera(int dy) {
        m_distance = m_distance * pow(0.99,dy*0.1);
    }

//    double getDistance() {
//        return m_distance;
//    }

//    Quat getOrientation() {
//        return m_orientation;
//    }

//    Vector3 getLookAt() {
//        return m_lookAt;
//    }


private:
    int m_mouse_x;
    int m_mouse_y;
    int m_camera_mode;
    double m_simulation_size;


    Vector3 m_lookAt;
    Quat m_orientation;
    double m_distance;
};

}

