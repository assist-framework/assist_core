#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <ros2/flow/data/BaseData.h>
#include <iostream>

namespace ros2::flow::qt {

class DataWidget : public QWidget, public BaseData::DataListener {
    Q_OBJECT
public:

    DataWidget(QWidget * parent,BaseData * d)
    : QWidget(parent)
    , m_data(d) {
        m_dirty = true;
//        m_isInput = true;
        m_data->addListener(this);
    }

    virtual ~DataWidget() {
        m_data->delListener(this);
    }

    void notifyDelete() override {
        delete this;
    }

    void notifyEndEdit() override {
        m_dirty = true;
        update();
    }

    virtual void readFromData() = 0;

    virtual void writeToData() = 0;

    void paintEvent(QPaintEvent * ev) override {
//        if (!m_isInput) return;

        if (m_dirty) {
            readFromData();
            m_dirty = false;
        }

        QWidget::paintEvent(ev);
    }

//    bool acceptInput(DDGNode * d) { return dynamic_cast<BaseData*>(d); }

//    void notify_delInput(DDGNode * /*in*/) override {
//        m_isInput = false;
//    }

//    virtual bool acceptOutput(DDGNode * /*out*/) { return false; }

//    std::string getValueTypeString() const { return "DataWidget"; }

protected:
    bool m_dirty;
//    bool m_isInput;
    BaseData * m_data;

public slots:
    void setWidgetDirty() {
        if (! m_dirty)
            writeToData();
    }

};

}
