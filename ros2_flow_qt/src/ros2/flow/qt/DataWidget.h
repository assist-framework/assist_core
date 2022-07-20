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
        m_data->addListener(this);
    }

    virtual ~DataWidget() {
        m_data->delListener(this);
    }

    void deleteData(BaseData * data) {
        data->delListener(this);
//        delete this;
    }

    void notifyEndEdit() override {
        m_dirty = true;
        update();
    }

    virtual void readFromData() = 0;

    virtual void writeToData() = 0;

    void paintEvent(QPaintEvent * ev) override {
        if (m_dirty) {
            readFromData();
            m_dirty = false;
        }

        QWidget::paintEvent(ev);
    }

protected:
    bool m_dirty;
    BaseData * m_data;

public slots:
    void setWidgetDirty() {
        if (! m_dirty) {
            helper::Scheduler::executeAsync([=](){
                writeToData();
            });
        }
    }

};

}
