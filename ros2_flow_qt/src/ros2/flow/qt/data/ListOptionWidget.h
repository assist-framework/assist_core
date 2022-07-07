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
        if (data.getValue().cbegin() == data.getValue().cend()) return;

        for (auto it=data.getValue().cbegin(); it!=data.getValue().cend();it++) {
            std::ostringstream ss;
            ss << *(it);
            addItem(ss.str().c_str());
        }


        unsigned it_id = 0;
        for (auto it=data.getValue().cbegin(); it!=data.getValue().cend();it++) {
            if (it == data.getValue().selected()) {
                setCurrentIndex(it_id);
                return;
            }
            it_id++;
        }
    }

    void writeToData(MyData & data) {
        if (data.getValue().cbegin() == data.getValue().cend()) return;

        unsigned sid = this->currentIndex();

        unsigned it_id = 0;
        for (auto it=data.getValue().cbegin(); it!=data.getValue().cend();it++) {
            if (it_id == sid) {
                //already the selected item
                if (data.getValue().selected() == it) return;

                data.beginEdit()->setSelected(it);
                data.endEdit();
                return;
            }
            it_id++;
        }
    }
};

}
