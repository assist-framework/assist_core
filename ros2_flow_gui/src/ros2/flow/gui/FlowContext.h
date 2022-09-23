#pragma once

#include <memory>
#include <set>
#include <ros2/flow/gui/FlowObject.h>
#include <ros2/flow/Context.h>
#include <ros2/flow/type/Mat.h>

namespace ros2::flow::gui {

class FlowContext;
class FlowView;

class FlowMutationListener {
public:

    virtual void objectCreated(FlowObject * obj) = 0;

    virtual void objectDeleted(FlowObject * obj) = 0;

    virtual void connectionCreated(FlowData * dsrc,FlowData * ddst) = 0;

    virtual void connectionDeleted(FlowData * dsrc,FlowData * ddst) = 0;

    virtual void objectMoved(FlowObject * obj) = 0;

    virtual void objectResized(FlowObject * obj) = 0;

    virtual void dataStatusChanged(FlowData * d) = 0;

    virtual void dataRegistered(FlowData * d) = 0;

    virtual void dataUnRegistered(FlowData * d) = 0;

    virtual void objectUpdate(FlowObject * obj) = 0;

    virtual void setSceneView(const Mat3x3d & , const Vec4d &) = 0;

    virtual void updateWindowTitle(std::string title) = 0;
};


class FlowContext : public flow::MultationListener {
public:
    friend class FlowData;
    friend class FlowObject;

    typedef std::shared_ptr<FlowContext> SPtr;

    virtual ~FlowContext();

//    std::string getApplicationDirPath();

    void load(std::string fileName);

    void save(std::string fileName,const Mat3x3d & R, const Vec4d & T);

    void loadPlugin(std::string lib_path);

    void addListener(FlowMutationListener* l);

    void removeListener(FlowMutationListener* l);

    static FlowContext * getGuiContext(flow::Context * ctx);

    //operations to model
    void do_model_createObject(std::string cn,std::string tn,std::map<std::string,std::string> param = std::map<std::string,std::string>());

    void do_model_deleteObject(flow::BaseObject *obj);

    void do_model_connect(ros2::flow::BaseData * src,ros2::flow::BaseData * dst);

    void do_model_disconnect(ros2::flow::BaseData * src,ros2::flow::BaseData * dst);

    void loadViewFile(std::string filename);

    inline flow::Context * getContext() { return m_context; }

    Vector2 getPos(ros2::flow::BaseObject * obj) {
        return m_flowObjects[obj]->getPos();
    }

    Vector2 getSize(ros2::flow::BaseObject * obj) {
        return m_flowObjects[obj]->getSize();
    }

    void setPos(ros2::flow::BaseObject * obj, const Vector2 & pos) {
        return m_flowObjects[obj]->move(pos);
    }

    void resize(ros2::flow::BaseObject * obj, const Vector2 & size) {
        return m_flowObjects[obj]->resize(size);
    }

private:
    flow::Context * m_context;
    std::map<ros2::flow::BaseObject *, FlowObject *> m_flowObjects;
    std::set<FlowMutationListener*> m_listeners;

    Mat3x3d m_T;
    Vec4d m_R;

    FlowContext(flow::Context * ctx);

    void saveViewFile(const Mat3x3d & R, const Vec4d & T);

    FlowObject* getObject(std::string name);

    FlowData * findData(flow::BaseData * );

    //callback From Model
    void notifyObjectCreated(flow::BaseObject * );

    void notifyObjectDeleted(flow::BaseObject * );

    void notifyDataRegistered(flow::BaseObject * , flow::BaseData * );

    void notifyDataUnRegistered(flow::BaseObject * ,flow::BaseData * );

    void notifyDataConnected(flow::BaseData *, flow::BaseData * );

    void notifyDataDisconnected(flow::BaseData *, flow::BaseData * );

    void notifyPluginLoaded(std::string plugin);

    void notifySceneChanged(std::string scene);





    //callback to viewers
    void flow_notifyUpdateObject(FlowObject * obj);

    void flow_notifyObjectMoved(FlowObject * obj);

    void flow_notifyObjectResized(FlowObject * obj);

    void flow_notifyDataStatusChanged(FlowData * d);

    void flow_notifyPluginLoaded(std::string title);

    void flow_notifySceneView(const Mat3x3d & T, const Vec4d & R);

};


}
