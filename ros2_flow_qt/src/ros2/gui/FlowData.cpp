#include <memory>
#include <QWidget>
#include <set>
#include <ros2/gui/FlowData.h>
#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/qt/DataWidgetFactory.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/qt/data/InternalDataWidget.h>
#include <ros2/flow/helper/Scheduler.h>
#include <QTextStream>
#include <ros2/gui/FlowView.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <thread>
#include <ros2/flow/qt/QTScheduler.h>

namespace ros2::gui {

FlowData::FlowData(FlowObject * obj, ros2::flow::BaseData * d)
: m_object(obj)
, m_data(d) {
//    m_name = m_data->getName();
//    m_type_name = m_data->getValueTypeString();
    if (m_data->hasOption(flow::DataOption::ADVANCED)) m_status = HIDDEN;
    else m_status = VISIBLE;
}

std::string FlowData::getName() { return m_data->getName(); }

std::string FlowData::getValueTypeString() { return m_data->getValueTypeString(); }

ros2::flow::BaseData * FlowData::getData() { return m_data; }

FlowObject * FlowData::getObject() { return m_object; }

void FlowData::switchStatus() {
    if (m_status == EXPORTED) setStatus(VISIBLE);
    else setStatus(EXPORTED);
}

void FlowData::setStatus(DataStatus s) {
    m_status = s;
    m_object->getContext()->flow_notifyDataStatusChanged(this);
}

QPointF FlowData::getInPos() const { return m_globalInputPos; }

QPointF FlowData::getOutPos() const { return m_globalOutputPos; }

bool FlowData::hidden() { return m_status == HIDDEN; }

void FlowData::setGlobalInPortPosition(QPointF p) { m_globalInputPos = p; }

void FlowData::setGlobalOutPortPosition(QPointF p) { m_globalOutputPos = p; }

DataStatus FlowData::getStatus() const { return m_status; }

}
