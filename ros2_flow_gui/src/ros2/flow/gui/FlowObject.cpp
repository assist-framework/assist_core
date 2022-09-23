#include <memory>
#include <set>
#include <ros2/flow/gui/FlowObject.h>
#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <ros2/flow/gui/FlowContext.h>

namespace ros2::flow::gui {

FlowObject::FlowObject(flow::BaseObject * o, FlowContext * ctx)
: m_object(o)
, m_context(ctx) {
    c_name.addInput(&m_object->d_name);
    c_name.addCallback([=]() { m_context->flow_notifyUpdateObject(this); });

    for (auto it=m_object->getDataFields().cbegin();it!=m_object->getDataFields().cend();it++) {
        registerData(*it);
    }


    m_width = 10;
    m_height = 10;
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

void FlowObject::setGlobalInPortPosition(ros2::flow::BaseData * d, Vec2d p) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return;

    m_datas[d]->setGlobalInPortPosition(p);
}

void FlowObject::setGlobalOutPortPosition(ros2::flow::BaseData * d, Vec2d p) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return;

    m_datas[d]->setGlobalOutPortPosition(p);
}

Vec2d FlowObject::getInPos(ros2::flow::BaseData * d) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return Vec2d();

    return it->second->getInPos();
}

Vec2d FlowObject::getOutPos(ros2::flow::BaseData * d) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return Vec2d();

    return it->second->getOutPos();
}

void FlowObject::move(const Vec2d & pos) {
    m_pos = pos;
    m_context->flow_notifyObjectMoved(this);
}

void FlowObject::resize(double w,double h) {
    m_width = w;
    m_height = h;
    m_context->flow_notifyObjectResized(this);
}

void FlowObject::resize(const Vector2 & size) {
    resize(size[0],size[1]);
}

double FlowObject::width() { return m_width; }

double FlowObject::height() { return m_height; }

Vec2d FlowObject::getPos() { return m_pos; }

Vec2d FlowObject::getSize() { return Vector2(m_width,m_height); }

FlowData * FlowObject::findData(ros2::flow::BaseData * d) {
    auto it = m_datas.find(d);
    if (it == m_datas.cend()) return NULL;

    return it->second;
}

}
