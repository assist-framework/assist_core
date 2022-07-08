#pragma once

#include <QWidget>
#include <QComboBox>
#include <ros2/flow/data/DataListOption.h>
#include <ros2/flow/qt/DataWidget.h>

namespace ros2::flow::qt {

template<class CONTAINER>
class ListOptionWidget : public QComboBox {
public:

    typedef Data<ListOption<CONTAINER> > MyData;

    ListOptionWidget(DataWidget* parent,const MyData & data)
    : QComboBox(parent) {
        readFromData(data);

        connect(this, QOverload<int>::of(&QComboBox::currentIndexChanged), [=](int ) { parent->setWidgetDirty(); });
    }

    void readFromData(const MyData & data) {
        clear();
        if (data.getValue().getVector() == NULL) return;

        for (auto it=data.getValue().getVector()->cbegin(); it!=data.getValue().getVector()->cend();it++) {
            std::ostringstream ss;
            ss << *(it);
            addItem(ss.str().c_str());
        }

        setCurrentIndex(data.getValue().getSelectedIndex());
    }

    void writeToData(MyData & data) {
        if (data.getValue().getVector() == NULL) return;

        unsigned sid = this->currentIndex();
        data.beginEdit()->setSelectedIndex(sid);
        data.endEdit();
    }
};

}
