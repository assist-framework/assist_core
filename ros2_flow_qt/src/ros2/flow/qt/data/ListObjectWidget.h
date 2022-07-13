#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/qt/DataWidget.h>
#include <QtCore/QObject>
#include <QtWidgets/QLineEdit>
#include <iostream>
#include <ros2/flow/BaseObject.h>
#include <QGroupBox>
#include <QLabel>
#include <QFormLayout>
#include <QTableView>
#include <QDialog>
#include <QCheckBox>
#include <map>
#include <qfiledialog.h>
#include <QPushButton>
#include <QFileIconProvider>
#include <QVector>
#include <QStandardItemModel>
#include <ros2/flow/data/DataFileName.h>
#include <ros2/flow/type/vector.h>
#include <ros2/flow/type/RigidTypes.h>
#include <QListWidget>
#include <QTreeWidgetItem>
#include <ros2/flow/qt/data/InternalDataWidget.h>
#include <ros2/flow/data/DataListObject.h>

namespace ros2::flow::qt {

class TreeWidgetItem : public QTreeWidgetItem {
public:
    TreeWidgetItem(ros2::flow::BaseObject * obj,QTreeWidgetItem * parent)
    : QTreeWidgetItem(parent)
    , m_visual(obj)
    , m_dialog(NULL) {
        setText(0, QString((m_visual->getClassName() + ":" + m_visual->getName()).c_str() ));
    }

    void deleteObject() {
        delete this;
    }

    virtual ~TreeWidgetItem() {
        if (m_dialog) m_dialog->close();
    }

    void openDialog() {
        if (m_dialog == NULL) {
            m_dialog = new QtDialogDataWidget(m_visual);

            for (auto it=m_visual->getDataFields().cbegin();it!=m_visual->getDataFields().cend();it++) {
                m_dialog->registerData(*it);
            }

            //just to set the point = NULL in case the dialog is close before the delete of the treewidget
            QObject::connect(m_dialog, &QWidget::destroyed, [=]() { m_dialog = NULL; } );
        }
    }

private:
    ros2::flow::BaseObject * m_visual;
    QtDialogDataWidget * m_dialog;
};

class ListObjectWidget : public QTreeWidget {
    Q_OBJECT
public:

    typedef Data<gl::DataListObject> MyData;

    ListObjectWidget(DataWidget* parent,const MyData & /*data*/)
    : QTreeWidget(parent) {
        connect(this, SIGNAL(itemDoubleClicked(QTreeWidgetItem *, int )), this, SLOT(openDataWidow(QTreeWidgetItem *, int )));
    }

    void addItemObj(ros2::flow::BaseObject * v) {
        m_items[v] = new TreeWidgetItem(v, invisibleRootItem());
    }

    void removeItemObj(ros2::flow::BaseObject * v) {
        auto it = m_items.find(v);

        if (it==m_items.cend()) return;

        delete it->second;
        m_items.erase(it);
    }

    void readFromData(const MyData & data) {
//        setChecked(data.getValue());
        for (auto it=data.getValue().getObjects().cbegin();it!=data.getValue().getObjects().cend();it++) {
            auto item = m_items.find(*it);
            if (item != m_items.cend()) continue;

            addItemObj(*it);
        }

        std::vector<flow::BaseObject*> toDelete;
        for (auto it=m_items.cbegin();it!=m_items.cend();it++) {
            auto object = data.getValue().getObjects().find(it->first);
            if (object != data.getValue().getObjects().cend()) continue;

            toDelete.push_back(it->first);
        }

        for (unsigned i=0;i<toDelete.size();i++) {
            removeItemObj(toDelete[i]);
        }
    }

    void writeToData(MyData & ) {}

public slots:
    void openDataWidow(QTreeWidgetItem * item, int /*col*/) {
        if (auto titem = dynamic_cast<TreeWidgetItem*>(item))
            titem->openDialog();
    }

private:
    std::map<ros2::flow::BaseObject *,QTreeWidgetItem *> m_items;

};

}
