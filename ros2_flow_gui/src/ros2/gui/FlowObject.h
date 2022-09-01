#pragma once

#include <ros2/gui/FlowData.h>
#include <map>

namespace ros2::gui {

class FlowContext;

class FlowObject {
public:
    friend class FlowData;
    friend class FlowContext;

    FlowObject(ros2::flow::BaseObject * o, FlowContext * ctx);

    virtual ~FlowObject();

    void showDialog();

    std::string getName();

    std::string getClassName();

    std::string getTemplateName();

    bool hasErr();

    bool hasWarn();

    ros2::flow::BaseObject * getObject();

    void move(const Vector2 & pos);

    void resize(double w,double h);

    double width();

    double height();

    Vector2 getPos();

    void setGlobalInPortPosition(ros2::flow::BaseData * d, Vector2 p);

    void setGlobalOutPortPosition(ros2::flow::BaseData * d, Vector2 p);

    Vector2 getInPos(ros2::flow::BaseData * d);

    Vector2 getOutPos(ros2::flow::BaseData * d);

    FlowData * registerData(flow::BaseData * d);

    void unRegisterData(flow::BaseData * d);

    FlowData * findData(ros2::flow::BaseData * d);

private:

    FlowData * findData(std::string name);

    FlowContext* getContext();

    FlowData* getData(const std::string & name);

    ros2::flow::BaseObject * m_object;
    std::map<ros2::flow::BaseData *, FlowData *> m_datas;
    ros2::flow::DataCallback c_name;
    FlowContext * m_context;
    Vector2 m_pos;
    double m_width;
    double m_height;
    ros2::flow::qt::QtDialogDataWidget * m_dialog;
};

}
