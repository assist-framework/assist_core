#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/gl/VisualParams.h>
#include <ros2/flow/type/BoundingBox.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/type/Quat.h>

#include <ros2/flow/gl/VisualModel.h>
#include <GL/glu.h>

#include <ros2/flow/DataCallback.h>

namespace ros2::flow::gl {

class Camera : public BaseVisualModel {
public:

    Data<BoundingBox> d_bbox;

    Camera()
    : d_bbox(initData(&d_bbox, "bbox", "BoundingBox of the scene"))
    , m_initialized(false) {}

    typedef std::shared_ptr<Camera> SPtr;

    virtual void resetCamera() = 0;

    virtual void computeBBox(BoundingBox * bbox) override {
        d_bbox.setValue(*bbox);
        if (bbox->isValid() && !m_initialized) {
            m_initialized = true;
            resetCamera();
        }
    }

protected:
    bool m_initialized;
};


class DefaultCamera : public Camera {
public:

    Data<Vector3> d_lookAt;
    Data<Quat> d_orientation;
    Data<double> d_distance;
    Data<bool> d_reset;

    DataCallback c_camera;

    DefaultCamera()
    : d_lookAt(initData(&d_lookAt,"lookAt", "Look at position of the camera"))
    , d_orientation(initData(&d_orientation,"orientation", "Orientation of the camera"))
    , d_distance(initData(&d_distance,0.0, "distance", "Distance of the camera"))
    , d_reset(initData(&d_reset,"reset", "Reset the camera")) {
        m_mouse_x = 0;
        m_mouse_y = 0;
        m_camera_mode = 0;

        c_camera.addInput(&d_reset);
        c_camera.addCallback(std::bind(&DefaultCamera::resetCamera,this));
    }

    void resetCamera() override {
        d_lookAt.setValue(Vector3(d_bbox.getValue().minBBoxPtr()[0] + d_bbox.getValue().maxBBoxPtr()[0],
                                  d_bbox.getValue().minBBoxPtr()[1] + d_bbox.getValue().maxBBoxPtr()[1],
                                  d_bbox.getValue().minBBoxPtr()[2] + d_bbox.getValue().maxBBoxPtr()[2]) * 0.5f);

        d_distance.setValue(d_bbox.getValue().norm()*1.2f);
        d_orientation.setValue(Quat::identity());
    }

    void draw(const VisualParams * /*flag*/) override {
        Vector3 Y=d_orientation.getValue().rotate(Vector3(0,1,0));
        Vector3 Z=d_orientation.getValue().rotate(Vector3(0,0,-1));

        Vector3 camera_position = d_lookAt.getValue() + Z * d_distance.getValue();
        Vector3 camera_lookAt = d_lookAt.getValue();

        glMatrixMode   ( GL_MODELVIEW );  // Select The Model View Matrix
        glLoadIdentity ( );               // Reset The Model View Matrix
        gluLookAt(camera_position[0], camera_position[1], camera_position[2],
                  camera_lookAt[0], camera_lookAt[1], camera_lookAt[2],
                  Y[0], Y[1], Y[2]);
    }

    void mousePressEvent(MouseEvent e) override {
        if (e.button() == MouseEvent::Left) {
            m_mouse_x = e.x();
            m_mouse_y = e.y();
            m_camera_mode = 1;
        } else if (e.button() == MouseEvent::Right) {
            m_mouse_x = e.x();
            m_mouse_y = e.y();
            m_camera_mode = 2;
        }
    }

    void mouseReleaseEvent(MouseEvent e) override {
        m_camera_mode = 0;
    }

    void wheelEvent ( WheelEvent e ) override {
        m_camera_mode = 0;
        zoomCamera(e.delta());
    }

    void mouseMoveEvent(MouseEvent e) override {
        int dx = e.x() - m_mouse_x;
        int dy = e.y() - m_mouse_y;

        m_mouse_x = e.x();
        m_mouse_y = e.y();

        if (m_camera_mode == 1) rotateCamera(dx,dy);
        else if (m_camera_mode == 2) translateCamera(dx,dy);
        else if (m_camera_mode == 3) zoomCamera(dy);
    }

    void rotateCamera(int dx,int dy) {
        Quat qx = Quat(Vector3(0,1,0),dx*-0.005);
        Quat qy = Quat(Vector3(1,0,0),dy*0.005);

        d_orientation.setValue(d_orientation.getValue() * qx*qy);
    }

    void translateCamera(int dx,int dy) {
        double simulation_size = d_bbox.getValue().norm();

        Vector3 X=d_orientation.getValue().rotate(Vector3(1,0,0))*0.001*simulation_size;
        Vector3 Y=d_orientation.getValue().rotate(Vector3(0,1,0))*0.001*simulation_size;

        d_lookAt.setValue(d_lookAt.getValue() + X*dx + Y*dy);
    }

    void zoomCamera(int dy) {
        d_distance.setValue(d_distance.getValue() * pow(0.99,dy*0.1));
    }


private:
    int m_mouse_x;
    int m_mouse_y;
    int m_camera_mode;




};

}

