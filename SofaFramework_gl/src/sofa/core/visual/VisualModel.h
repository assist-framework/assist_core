#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/type/BoundingBox.h>

namespace sofa::core::visual {

class VisualModel : public sofa::core::objectmodel::BaseObject {
public:

    typedef std::shared_ptr<VisualModel> SPtr;

    virtual sofa::core::objectmodel::BaseObject * getOwner() = 0;

    virtual void draw(const core::visual::VisualParams * /*flag*/) = 0;

    virtual void computeBBox(sofa::type::BoundingBox & /*boox*/) = 0;

};


template<class OBJECT>
class TVisualModel : public VisualModel {
public:

    TVisualModel(OBJECT * obj) : m_object(obj) {}

    virtual void draw(OBJECT * obj, const core::visual::VisualParams * /*flag*/) = 0;

    virtual void computeBBox(OBJECT * obj, sofa::type::BoundingBox & /*boox*/) = 0;

    void draw(const core::visual::VisualParams * flag) override { draw(m_object,flag); }

    void computeBBox(sofa::type::BoundingBox & bbox) override { computeBBox(m_object,bbox); }

    sofa::core::objectmodel::BaseObject * getOwner() override {
        return m_object;
    }

private:
    OBJECT * m_object;
};

}

