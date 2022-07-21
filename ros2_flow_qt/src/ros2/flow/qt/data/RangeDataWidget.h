#pragma once

#include <ros2/flow/data/RangeData.h>
#include <ros2/flow/qt/DataWidget.h>
#include <QLabel>
#include <QSlider>
#include <QLineEdit>

namespace ros2::flow::qt {

template<int C,class T>
class QTrackBarWidget : public QWidget {
//    Q_OBJECT //Cannot declare a Q_OBJECT as the object is template
public:
    typedef Data<TRange<C,T> > MyData;

    QTrackBarWidget(flow::qt::DataWidget * parent,const MyData & data) : QWidget(parent) {
        m_scale = 1.0 / data.getValue().interval();

        setLayout(new QHBoxLayout(this));
        for (unsigned i=0;i<C;i++) {
            QWidget * slidersNamed = new QWidget(this);
            slidersNamed->setLayout(new QVBoxLayout());


            QLineEdit * label = new QLineEdit(QString::number(data.getValue()[i]), slidersNamed);
            label->setAlignment(Qt::AlignHCenter);
            label->setMinimumHeight(30);
            slidersNamed->layout()->addWidget(label);
            m_labels.push_back(label);

            QSlider * slider = new QSlider( Qt::Horizontal, this);
            slider->setTickInterval(data.getValue().interval());
            slider->setMinimumHeight(30);
            slider->setRange(data.getValue().min() * m_scale,data.getValue().max() * m_scale);
            slider ->setSliderPosition(data.getValue()[i] * m_scale);

//            slider->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
            QObject::connect(label , &QLineEdit::editingFinished, [=]{
                double value = label->text().toDouble();
                slider->setSliderPosition(value * m_scale);
            });

            QObject::connect(slider, &QSlider::valueChanged,   parent, &flow::qt::DataWidget::setWidgetDirty);
            QObject::connect(slider, &QSlider::sliderReleased, parent, &flow::qt::DataWidget::setWidgetDirty);

            m_slider.push_back(slider);
            slidersNamed->layout()->addWidget(slider);

            layout()->addWidget(slidersNamed);

            parent->setFixedHeight(100*C);
        }
    }

    void readFromData(const MyData & data) {
        const TRange<C,T> & t = data.getValue();

        for (unsigned i=0;i<C;i++) {
            m_slider[i]->setSliderPosition(t[i] * m_scale);
            m_labels[i]->setText(QString::number(t[i]));
        }
    }

    void writeToData(MyData & data) {
        TRange<C,T> & t = *data.beginEdit();
        for (unsigned i=0;i<C;i++) {
            double v = m_slider[i]->value() / m_scale;
            t.setVal(i,v);
        }

        data.endEdit();
    }

private:
    std::vector<QLineEdit * > m_labels;
    std::vector<QSlider * > m_slider;
    double m_scale;
};

}
