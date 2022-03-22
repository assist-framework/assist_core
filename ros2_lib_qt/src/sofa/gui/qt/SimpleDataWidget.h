#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <QWidget>
#include <QLineEdit>
#include <sofa/gui/qt/DataWidget.h>
#include <iostream>

namespace sofa {

namespace gui {

namespace qt {

class SimpleDataWidget : public DataWidget {
public:

    SimpleDataWidget(QWidget* parent,const char* name, sofa::core::objectmodel::BaseData * d)
    : DataWidget(parent,name,d) {
        setParent(parent);
        m_widget = new QLineEdit(this);
        setLayout(new QVBoxLayout(this));
        layout()->addWidget(m_widget);
        m_widget->setVisible(true);
        connect(m_widget, &QLineEdit::textChanged, [=]() { m_modified = true; });
        connect(m_widget, &QLineEdit::editingFinished, [=]() {
            if (m_modified) sofa::gui::qt::DataWidget::setWidgetDirty();
        });
        readFromData();
        m_modified = false;
    }

    void readFromData() override {
        m_widget->setText(m_data->toString().c_str());
        m_modified = false;
    }

    void writeToData() override {
        m_data->setValue(m_widget->text().toStdString().c_str());
        m_modified = false;
    }

protected:
    QLineEdit * m_widget;
    bool m_modified;
};

}

}

}
