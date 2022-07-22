#pragma once

#include <ros2/flow/qt/DataWidget.h>

namespace ros2::flow::qt {

template<class DATA, class WIDGET>
class GenericDataWidget : public DataWidget {
public:
    typedef DATA MyData;
    typedef WIDGET MyWidget;

    GenericDataWidget(QWidget* parent,MyData* d)
    : DataWidget(parent,d)
    , m_data(d) {
        m_widget = new MyWidget(this, *m_data);
        m_widget->setParent(this);
        setLayout(new QVBoxLayout(this));
        layout()->addWidget(m_widget);
        m_widget->setVisible(true);

        setMinimumHeight(m_widget->height());
        setMinimumWidth(m_widget->width());

//        m_data->addOutput(this);
    }

//    virtual ~GenericDataWidget() {
//        delInput(m_data);
//    }

    virtual void readFromData() override {
        m_widget->readFromData(*m_data);
    }

    virtual void writeToData() override {

        m_widget->writeToData(*m_data);
    }

protected:
    MyData * m_data;
    MyWidget * m_widget;
};

}
