#pragma once

#include <memory>
#include <QWidget>
#include <set>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/qt/data/InternalDataWidget.h>

namespace ros2::gui {

class FlowContext;
class FlowData;
class FlowObject;

enum DataStatus { HIDDEN, VISIBLE, EXPORTED};

class FlowData {
public:
    friend class FlowObject;
    friend class FlowContext;

    FlowData(FlowObject * obj, ros2::flow::BaseData * d);

    std::string getName();

    std::string getValueTypeString();

    FlowObject * getObject();

    void setStatus(DataStatus s);

    QPointF getInPos() const;

    QPointF getOutPos() const;

    bool hidden();

    void setGlobalInPortPosition(QPointF p);

    void setGlobalOutPortPosition(QPointF p);

    DataStatus getStatus() const;

    ros2::flow::BaseData * getData();

    void switchStatus();

private:
    QPointF m_globalInputPos,m_globalOutputPos;
    DataStatus m_status;
//    std::string m_name;
//    std::string m_type_name;
    FlowObject * m_object;
    ros2::flow::BaseData * m_data;
};

}
