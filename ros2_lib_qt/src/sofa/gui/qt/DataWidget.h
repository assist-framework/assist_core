#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <sofa/core/objectmodel/BaseData.h>
#include <sofa/helper/Factory.h>
#include <iostream>

namespace sofa {

namespace gui {

namespace qt {

class DataWidget : public QWidget, public sofa::core::objectmodel::DDGNode {
    Q_OBJECT
public:

    struct CreatorArgument {
        std::string name;
        core::objectmodel::BaseData* data;
        QWidget * parent;
        bool readOnly;
    };

    DataWidget(QWidget * parent,const char* /*name*/,core::objectmodel::BaseData * d)
    : QWidget(parent)
    , m_data(d) {
        m_dirty = false;
        m_data->addOutput(this);
    }

    virtual ~DataWidget() {
        m_data->delOutput(this);
    }

    void notifyEndEdit() override {
        m_dirty = true;
        update();
    }

    template<class T>
    static T* create(T*, const CreatorArgument& arg) {
        typename T::MyData* data = dynamic_cast<typename T::MyData*>(arg.data);
        if(!data) return NULL;

        T* instance = new T(arg.parent, arg.name.c_str(), data);

        if ( !instance->createWidgets() ) {
            delete instance;
            instance = NULL;
        }

        if (instance) instance->setDataReadOnly(arg.readOnly);

        return instance;
    }

    static DataWidget* create(const CreatorArgument& arg);

    virtual void readFromData() = 0;

    virtual void writeToData() = 0;

    void paintEvent(QPaintEvent * ev) override {
        if (m_dirty) {
            readFromData();
            m_dirty = false;
        }

        QWidget::paintEvent(ev);
    }

    bool acceptInput(DDGNode *) { return true; }

    void addInput(DDGNode * /*in*/) override { }

    void delInput(DDGNode * /*in*/) override { }

protected:
    core::objectmodel::BaseData * m_data;
    bool m_dirty;

public slots:
    void setWidgetDirty() {
        if (! m_dirty) writeToData();
    }

};

typedef sofa::helper::Factory<std::string, DataWidget, DataWidget::CreatorArgument> DataWidgetFactory;

}

}

}
