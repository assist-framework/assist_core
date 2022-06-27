#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/gl/VisualModel.h>
#include <ros2/flow/gl/VisualFactory.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/gl/DisplayFlags.h>
#include <ros2/flow/gl/Camera.h>
#include <ros2/flow/type/vector.h>
#include <set>

namespace std {

inline std::istream& operator >> ( std::istream& in, std::vector<ros2::flow::BaseObject *> & ) { return in; }

inline std::ostream& operator << ( std::ostream& out, const std::vector<ros2::flow::BaseObject *> & ) { return out; }

inline std::istream& operator >> ( std::istream& in, std::set<ros2::flow::BaseObject *> & ) { return in; }

inline std::ostream& operator << ( std::ostream& out, const std::set<ros2::flow::BaseObject *> & ) { return out; }


}

namespace ros2::flow::gl {

class GuiGLUT : public ros2::flow::BaseObject, public ros2::flow::Context::MutationListener {
public:

    Data<bool> d_show;
    Data<Camera> d_camera;
    Data<VisualParams> d_params;
    Data<std::set<ros2::flow::BaseObject *>> d_visuals;

    GuiGLUT();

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
//            v->initVisual();

            d_visuals.beginEdit()->insert(v.get());
            d_visuals.endEdit();
        }
    }

    void notifyObjectDeleted(flow::BaseObject * o) {
        auto it = m_visuals.find(o);
        if (it==m_visuals.cend()) return;

        d_visuals.beginEdit()->erase(it->second.get());
        d_visuals.endEdit();

        m_visuals.erase(it);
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
