#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/gl/VisualParams.h>
#include <ros2/flow/type/BoundingBox.h>
#include <ros2/flow/gl/GlEvent.h>

namespace ros2::flow::gl {

class BaseVisualModel : public BaseObject {
public:

    typedef std::shared_ptr<BaseVisualModel> SPtr;

    virtual BaseObject * getOwner() { return this; }

    virtual void draw(const VisualParams * /*flag*/) = 0;

    virtual void initVisual() {}

    virtual void computeBBox(BoundingBox * /*boox*/) = 0;

    virtual void mousePressEvent(MouseEvent /*e*/) {}

    virtual void mouseReleaseEvent(MouseEvent /*e*/) {}

    virtual void wheelEvent ( WheelEvent /*e*/) {}

    virtual void mouseMoveEvent(MouseEvent /*e*/) {}

};

template<class OBJECT>
class VisualModel : public BaseVisualModel {
public:

    VisualModel(OBJECT * obj) : m_object(obj) {}

    virtual void draw(OBJECT * obj, const VisualParams * /*flag*/) = 0;

    virtual void computeBBox(OBJECT * obj, BoundingBox * /*boox*/) = 0;

    virtual void initVisual(OBJECT * /*obj*/) {}

    void initVisual() override { initVisual(m_object); }

    void draw(const VisualParams * flag) override { draw(m_object,flag); }

    void computeBBox(BoundingBox * bbox) override { computeBBox(m_object,bbox); }

    BaseObject * getOwner() override {
        return m_object;
    }

private:
    OBJECT * m_object;
};

}

