#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <QWidget>
#include <QLineEdit>
#include <ros2/flow/qt/DataWidget.h>
#include <iostream>

namespace ros2::flow::qt {

class SimpleDataWidget : public DataWidget {
public:

    SimpleDataWidget(QWidget* parent, BaseData * d)
    : DataWidget(parent)
    , m_data(d){
        setParent(parent);
        m_widget = new QLineEdit(this);
        setLayout(new QVBoxLayout(this));
        layout()->addWidget(m_widget);
        m_widget->setVisible(true);
        connect(m_widget, &QLineEdit::textChanged, [=]() { m_modified = true; });
        connect(m_widget, &QLineEdit::editingFinished, [=]() {
            if (m_modified) DataWidget::setWidgetDirty();
        });
        m_modified = false;

        setMinimumHeight(m_widget->height());
        setMinimumWidth(m_widget->width());

        m_data->addOutput(this);
        readFromData();
    }

    //normally no need to do that it's done tin DGNode
    virtual ~SimpleDataWidget() {
        delInput(m_data);
    }

    void readFromData() override {
        m_widget->setText(m_data->getValueString().c_str());
        m_modified = false;
    }

    void writeToData() override {
        m_data->setValue(m_widget->text().toStdString().c_str());
        m_modified = false;
    }

protected:
    BaseData * m_data;
    QLineEdit * m_widget;
    bool m_modified;
};

}
