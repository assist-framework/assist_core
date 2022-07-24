#include <memory>
#include <QWidget>
#include <set>
#include <ros2/gui/FlowObject.h>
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
#include <ros2/gui/FlowContext.h>

namespace ros2::gui {

FlowObject::FlowObject(flow::BaseObject * o, FlowContext * ctx)
: m_object(o)
, m_context(ctx) {
    c_name.addInput(&m_object->d_name);
    c_name.addCallback([=]() { m_context->flow_notifyUpdateObject(this); });

    for (auto it=m_object->getDataFields().cbegin();it!=m_object->getDataFields().cend();it++) {
        registerData(*it);
    }

    m_dialog = NULL;
    m_width = 10;
    m_height = 10;
}

FlowObject::~FlowObject() {
    if (m_dialog) m_dialog->close();
}

FlowData * FlowObject::registerData(flow::BaseData * d) {
    auto it = m_datas.find(d);
    if (it!=m_datas.cend()) return it->second;

    FlowData * fd = new FlowData(this,d);
    m_datas[d] = fd;
    return fd;
}

void FlowObject::unRegisterData(flow::BaseData * d) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return;

    m_datas.erase(it);
    delete it->second;
}

void FlowObject::showDialog() {
    if (m_dialog == NULL) {
        m_dialog = new ros2::flow::qt::QtDialogDataWidget(m_object);
        for (auto it=m_datas.cbegin();it!=m_datas.cend();it++) {
            m_dialog->registerData(it->first);
        }

        //just to set the point = NULL in case the dialog is close before the delete of the treewidget
        QObject::connect(m_dialog, &QWidget::destroyed, [=]() { m_dialog = NULL; } );
    }

    m_dialog->show();
    m_dialog->setFocus();
}

std::string FlowObject::getName() { return m_object->getName(); }

std::string FlowObject::getClassName() { return m_object->getClassName(); }

std::string FlowObject::getTemplateName() { return m_object->getTemplateName(); }

bool FlowObject::hasErr() { return ! m_object->serr.empty(); }

bool FlowObject::hasWarn() { return ! m_object->sout.empty(); }

ros2::flow::BaseObject * FlowObject::getObject() { return m_object; }

FlowContext* FlowObject::getContext() { return m_context; }

FlowData* FlowObject::getData(const std::string & name) {
    for (auto it=m_datas.begin();it!=m_datas.end();it++) {
        if (it->first->getName() == name)
            return it->second;
    }
    return NULL;
}

void FlowObject::setGlobalInPortPosition(ros2::flow::BaseData * d, QPointF p) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return;

    m_datas[d]->setGlobalInPortPosition(p);
}

void FlowObject::setGlobalOutPortPosition(ros2::flow::BaseData * d, QPointF p) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return;

    m_datas[d]->setGlobalOutPortPosition(p);
}

QPointF FlowObject::getInPos(ros2::flow::BaseData * d) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return QPointF();

    return it->second->getInPos();
}

QPointF FlowObject::getOutPos(ros2::flow::BaseData * d) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return QPointF();

    return it->second->getOutPos();
}

void FlowObject::move(const QPointF & pos) {
    m_pos = pos;
    m_context->flow_notifyObjectMoved(this);
}

void FlowObject::resize(double w,double h) {
    m_width = w;
    m_height = h;
    m_context->flow_notifyObjectResized(this);
}

double FlowObject::width() { return m_width; }

double FlowObject::height() { return m_height; }

QPointF FlowObject::getPos() { return m_pos; }

FlowData * FlowObject::findData(ros2::flow::BaseData * d) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return NULL;

    return it->second;
}

}
