#pragma once

#include <memory>
#include <set>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/type/Vec.h>

namespace ros2::flow::gui {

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

    Vector2 getInPos() const;

    Vector2 getOutPos() const;

    bool hidden();

    void setGlobalInPortPosition(Vector2 p);

    void setGlobalOutPortPosition(Vector2 p);

    DataStatus getStatus() const;

    ros2::flow::BaseData * getData();

    void switchStatus();

private:
    Vector2 m_globalInputPos,m_globalOutputPos;
    DataStatus m_status;
    FlowObject * m_object;
    ros2::flow::BaseData * m_data;
};

}
