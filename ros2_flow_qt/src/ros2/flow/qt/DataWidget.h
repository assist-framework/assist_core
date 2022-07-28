#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <ros2/flow/data/BaseData.h>
#include <iostream>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/qt/QTScheduler.h>

namespace ros2::flow::qt {

class DataWidget : public QWidget, public DataListener {
    Q_OBJECT
public:

    DataWidget(QWidget * parent,BaseData * d)
    : QWidget(parent)
    , m_data(d) {
        m_dirty = true;
        m_deleting = false;
        m_data->addListener(this,std::bind(&DataWidget::notify_endEdit,this));
    }

    virtual ~DataWidget() {
        m_data->delListener(this);
    }

    void notify_deleteData(BaseData * data) {
        m_deleting = true;
        data->delListener(this);
//        delete this;
    }

    void notify_endEdit() {
        if (m_deleting) return;
        m_dirty = true;
        update();
    }

    virtual void readFromData() = 0;

    virtual void writeToData() = 0;

    void paintEvent(QPaintEvent * ev) override {
        if (m_deleting) return;

        if (m_dirty) {
            readFromData();
            m_dirty = false;
        }

        QWidget::paintEvent(ev);
    }

protected:
    bool m_dirty;
    bool m_deleting;
    BaseData * m_data;

public slots:
    void setWidgetDirty() {
        if (m_deleting) return;

        if (! m_dirty) {
            helper::Scheduler::executeAsync([=](){
                writeToData();
            });
        }
    }

};

}
