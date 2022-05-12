#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <ros2/flow/BaseData.h>
#include <iostream>

namespace ros2::flow::qt {

class DataWidget : public QWidget, public DDGNode {
    Q_OBJECT
public:

    DataWidget(QWidget * parent)
    : QWidget(parent) {
        m_dirty = true;
        m_isInput = true;
    }

    void notifyEndEdit() override {
        m_dirty = true;
        update();
    }

    virtual void readFromData() = 0;

    virtual void writeToData() = 0;

    void paintEvent(QPaintEvent * ev) override {
        if (!m_isInput) return;

        if (m_dirty) {
            readFromData();
            m_dirty = false;
        }

        QWidget::paintEvent(ev);
    }

    bool acceptInput(DDGNode *) { return true; }

    void addInput(DDGNode * /*in*/) override { }

    void delInput(DDGNode * in) override {
        if (m_isInput) in->delOutput(this);
        m_isInput = false;
    }

    virtual bool acceptOutput(DDGNode * /*out*/) { return false; }

    virtual void addOutput(DDGNode * /*out*/) {}

    virtual void delOutput(DDGNode * /*out*/) {}

    std::string getValueTypeString() const {
        return "DataWidget";
    }

protected:
    bool m_dirty;
    bool m_isInput;

public slots:
    void setWidgetDirty() {
        if (! m_dirty) writeToData();
    }

};

}
