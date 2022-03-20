#pragma once

#include <sofa/core/objectmodel/BaseObject.h>
#include <sofa/core/visual/VisualParams.h>
#include <sofa/type/BoundingBox.h>
#include <sofa/helper/Factory.h>

namespace sofa::core::visual {

class VisualModel {
public:

    typedef std::shared_ptr<VisualModel> SPtr;

    struct CreatorArgument {
        core::objectmodel::BaseObject * object;
    };

    virtual void draw(const core::visual::VisualParams * /*flag*/) = 0;

    virtual void computeBBox(sofa::type::BoundingBox & /*boox*/) = 0;

//    template<class T>
//    static T* create(T*, const CreatorArgument& arg) {
//        typename T::MyObject* object = dynamic_cast<typename T::MyObject*>(arg.object);
//        if(!object) return NULL;
//        return new T(object);
//    }

    static VisualModel* create(const CreatorArgument& arg);

};


template<class OBJECT>
class TVisualModel {
public:

    TVisualModel(OBJECT * obj) : m_object(obj) {}

    virtual void draw(OBJECT * obj, const core::visual::VisualParams * /*flag*/) = 0;

    virtual void computeBBox(OBJECT * obj, sofa::type::BoundingBox & /*boox*/) = 0;

    void draw(const core::visual::VisualParams * flag) override { draw(m_object,flag); }

    void computeBBox(sofa::type::BoundingBox & bbox) { computeBBox(m_object,bbox); }

private:
    OBJECT * m_object;
};


typedef sofa::helper::Factory<std::string, VisualModel, VisualModel::CreatorArgument> VisualModelFactory;

}

