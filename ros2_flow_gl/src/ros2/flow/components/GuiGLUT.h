#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/gl/VisualModel.h>
#include <ros2/flow/gl/VisualFactory.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/gl/data/DisplayFlags.h>
#include <ros2/flow/gl/data/Camera.h>
#include <ros2/flow/type/vector.h>

namespace std {

template<>
inline std::istream& operator >> ( std::istream& in, std::vector<ros2::flow::BaseObject *> & ) { return in; }

template<>
inline std::ostream& operator << ( std::ostream& out, const std::vector<ros2::flow::BaseObject *> & v) {
    for (unsigned i=0;i<v.size();i++) out << v[i]->getName() << " ";
    return out;
}

}

namespace ros2::flow::gl {

class GuiGLUT : public ros2::flow::BaseObject, public ros2::flow::Context::MutationListener {
public:

    Data<bool> d_show;
    Data<Camera> d_camera;
    Data<VisualParams> d_params;
    Data<std::vector<ros2::flow::BaseObject *>> d_visuals;

    DataCallback c_callback;

    GuiGLUT()
    : d_show(initData(&d_show, true, "show", "Show"))
    , d_camera(initData(&d_camera, "camera", "Camera"))
    , d_params(initData(&d_params, "vparams", "DisplayFlags"))
    , d_visuals(initData(&d_visuals, "visuals", "Visuals")) {
        c_callback.addInput(&d_show);
        c_callback.addCallback([=]() {
            if (d_show.getValue()) openWindow();
            else closeWindow();
        });

        ros2::flow::helper::Scheduler::addScheduler(this,
                                                    std::bind(&GuiGLUT::update,this),
                                                    100);

    }

    void init() {
        openWindow();
    }

    virtual ~GuiGLUT() {
        ros2::flow::helper::Scheduler::removeScheduler(this);
    }

    void update();

    void display();

    void openWindow();

    void closeWindow();

    void initVisual();

    void mouse(int button, int state, int x, int y);

    void reshape(int w, int h);

    void motion(int x, int y);

    void setContext(Context * c) override {
        ros2::flow::BaseObject::setContext(c);
        c->addListener(this);

    }

    void notifyObjectCreated(flow::BaseObject * o) {
        flow::gl::BaseVisualModel::SPtr v = ros2::flow::gl::VisualFactory::create(o->toSPtr());
        if (v!=NULL) {
            m_visuals[o] = v;
            v->init();
            v->initVisual();

            d_visuals.beginEdit()->push_back(o);
            d_visuals.endEdit();
        }
    }

    void notifyObjectDeleted(flow::BaseObject * o) {
        m_visuals.erase(o);
    }

    void notifyDataRegistered(flow::BaseObject * ,flow::BaseData * ) {}

    void notifyDataUnRegistered(flow::BaseObject * ,flow::BaseData * ) {}

    void notifyConnected(flow::BaseData * ,flow::BaseData * ) {}

    void notifyDisconnected(flow::BaseData * ,flow::BaseData * ) {}

private:
    std::map<ros2::flow::BaseObject*, flow::gl::BaseVisualModel::SPtr> m_visuals;
    unsigned m_window_width;
    unsigned m_window_height;
};

}
