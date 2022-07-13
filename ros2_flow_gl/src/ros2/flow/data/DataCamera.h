#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/data/VisualParams.h>
#include <ros2/flow/type/BoundingBox.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/type/Quat.h>

#include <ros2/flow/gl/VisualModel.h>
#include <GL/glu.h>

#include <ros2/flow/data/DataCallback.h>

namespace ros2::flow::gl {

class CameraObject {
public:

    virtual void mouseLeftPressed(int x, int y) = 0;

    virtual void mouseRightPressed(int x, int y) = 0;

    virtual void mouseReleased() = 0;

    virtual void wheelEvent ( double delta ) = 0;

    virtual void mouseMoveEvent(int x, int y) = 0;

    virtual void draw() = 0;
};

class Camera {
public:

    Camera() : m_owner(NULL) {}

    Camera(CameraObject * obj) : m_owner(obj) {}

    friend std::istream& operator >> ( std::istream& in, Camera & ) { return in; }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const Camera & ) { return out; }

    void mouseLeftPressed(int x, int y) const {
        if (m_owner) m_owner->mouseLeftPressed(x,y);
    }

    void mouseRightPressed(int x, int y) const {
        if (m_owner) m_owner->mouseRightPressed(x,y);
    }

    void mouseReleased() const {
        if (m_owner) m_owner->mouseReleased();
    }

    void wheelEvent ( double delta ) const {
        if (m_owner) m_owner->wheelEvent(delta);
    }

    void mouseMoveEvent(int x, int y) const {
        if (m_owner) m_owner->mouseMoveEvent(x,y);
    }

    void draw() const {
        if (m_owner) m_owner->draw();
    }

private:
    CameraObject * m_owner;

};

}

