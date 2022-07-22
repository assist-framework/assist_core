#pragma once

#include <memory>
#include <QtWidgets/QGraphicsObject>
#include <QtCore/QObject>
#include <QGraphicsProxyWidget>
#include <QLabel>
#include <QCheckBox>
#include <QDialog>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QTextEdit>
#include <QTabWidget>
#include <QScrollArea>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/qt/DataWidgetFactory.h>

namespace ros2::flow::qt {

class QDataWidget : public QGroupBox  {
    Q_OBJECT
public :

    QDataWidget(ros2::flow::BaseData * data,QWidget * parent)
    : QGroupBox(data->getName().c_str(),parent)
    , m_data(data) {
        m_name = m_data->getName();
        m_value_type = m_data->getValueTypeString();

        setLayout(new QVBoxLayout);
        setPalette(Qt::transparent);
        layout()->setAlignment(Qt::AlignCenter);
        m_widget = NULL;
        visibleWidget();        
    }

    virtual ~QDataWidget() {
        deleteWidget();
    }

    void deleteWidget() {
        if (m_widget) {
            layout()->removeWidget(m_widget);
            delete m_widget;
            m_widget = NULL;
        }
    }

    void hideWidget() {
        setVisible(false);
        deleteWidget();
    }

    void visibleWidget() {
        setVisible(true);
        deleteWidget();
    }

    void exportWidget() {
        setVisible(true);
        if (m_widget == NULL) {
            m_widget = flow::qt::DataWidgetFactory::getFactory()->create(this,m_data);

            if (m_widget) {
                layout()->addWidget(m_widget);
            }
        }
    }

    ros2::flow::BaseData * getData() const {
        return m_data;
    }

    std::string getName() {
        return m_name;//m_data->getName();
    }

    std::string getValueTypeString() {
        return m_value_type;//m_data->getValueTypeString();
    }

private:
    std::string m_name;
    std::string m_value_type;
    ros2::flow::BaseData * m_data;
    QWidget * m_widget;


};

class InternalDataWidget : public QWidget {
        Q_OBJECT
public:
    InternalDataWidget() {
        setLayout(new QVBoxLayout);
        setPalette(Qt::transparent);
//        setVisible(true);
//        setSizePolicy(QSizePolicy::Minimum,QSizePolicy::Minimum);
        setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    }

    virtual ~InternalDataWidget() {
        for (auto it=m_dataWidgets.cbegin();it!=m_dataWidgets.cend();it++) {
            delete *it;
        }
    }

    QDataWidget * getDataAt(int x, int y) {
        if (QDataWidget * w = dynamic_cast<QDataWidget *>(childAt(x,y))) {
            if (w->isVisible()) return w;
        }
        return NULL;
    }

    const std::set<QDataWidget *> & getDataWidgets() {
        return m_dataWidgets;
    }

    void unregisterData(ros2::flow::BaseData * data) {
        QDataWidget * dw = getDataWidget(data);
        if (dw == NULL) return;

        m_dataWidgets.erase(dw);
        layout()->removeWidget(dw);
        delete dw;
    }

    void clearData() {
        for (auto it=m_dataWidgets.cbegin();it!=m_dataWidgets.cend();it++) {
            delete *it;
        }
        m_dataWidgets.clear();
    }

    QDataWidget * registerData(ros2::flow::BaseData * data) {
        QDataWidget * dw = new QDataWidget(data,this);
        m_dataWidgets.insert(dw);
        layout()->addWidget(dw);
        dw->show();
        return dw;
    }

    QDataWidget * getDataWidget(ros2::flow::BaseData * data) {
        for (auto it=m_dataWidgets.cbegin();it!=m_dataWidgets.cend();it++) {
            QDataWidget * dw = *it;
            if (dw->getData() == data) {
                return dw;
            }
        }

        return NULL;
    }

private:
    std::set<QDataWidget *> m_dataWidgets;
};

class QtDataListWidget : public QScrollArea {
    Q_OBJECT
public:
    QtDataListWidget(QWidget * parent)
    : QScrollArea(parent) {
        m_scrollAreaContent = new QWidget();
        m_scrollAreaContent->setLayout(new QVBoxLayout);

        setHorizontalScrollBarPolicy( Qt::ScrollBarAlwaysOff );
        setVerticalScrollBarPolicy( Qt::ScrollBarAsNeeded );
        setWidgetResizable( true );
        setWidget( m_scrollAreaContent );
    }

    virtual ~QtDataListWidget() {
        for (auto it=m_dataWidgets.cbegin();it!=m_dataWidgets.cend();it++)
            delete (*it);

        delete m_scrollAreaContent;
    }

    void clearData() {
        for (auto it=m_dataWidgets.cbegin();it!=m_dataWidgets.cend();it++) {
            delete *it;
        }
        m_dataWidgets.clear();
    }

    QDataWidget * registerData(ros2::flow::BaseData * data) {
        QDataWidget * dw = new QDataWidget(data,this);
        m_dataWidgets.insert(dw);
        dw->exportWidget();
        m_scrollAreaContent->layout()->addWidget(dw);
        return dw;
    }

    void unregisterData(ros2::flow::BaseData * data) {
        for (auto it=m_dataWidgets.cbegin();it!=m_dataWidgets.cend();it++) {
            QDataWidget * dw = *it;
            if (dw->getData() == data) {
                m_scrollAreaContent->layout()->removeWidget(dw);
                m_dataWidgets.erase(it);
                delete dw;
            }
        }
    }

private:
    std::set<QDataWidget *> m_dataWidgets;
    QWidget * m_scrollAreaContent;
};


class TerminalComponent : public QTextEdit {
    Q_OBJECT
public :
    TerminalComponent(ros2::flow::BaseObject * obj,QWidget * parent)
    : QTextEdit(parent)
    , m_object(obj) {}

    void paintEvent(QPaintEvent* event) {
        if (m_object->sendl.size()) {
            moveCursor (QTextCursor::End);
            insertPlainText(m_object->sendl.getLog().c_str());
            m_object->sout.reset();
            m_object->serr.reset();
            m_object->sendl.clear();
        }

        QTextEdit::paintEvent(event);
    }

private:
    ros2::flow::BaseObject * m_object;
};

class QtDialogDataWidget : public QWidget {
    Q_OBJECT
public:

    QtDialogDataWidget(ros2::flow::BaseObject * obj)
    : QWidget(NULL) {
        setLayout(new QVBoxLayout());

        m_tab = new QTabWidget(this);
        m_datalist = new QtDataListWidget(m_tab);
        m_terminal = new TerminalComponent(obj,m_tab);

        m_tab->addTab(m_datalist,"Data");
        m_tab->addTab(m_terminal,"Terminal");

        setWindowTitle(QString(obj->getClassName().c_str()));
        layout()->addWidget(m_tab);
        setWindowFlag(Qt::WindowType::Window);

        setAttribute( Qt::WA_DeleteOnClose );

        setFocus();
        show();
    }

    virtual ~QtDialogDataWidget() {
        delete m_terminal;
        delete m_datalist;
        delete m_tab;
    }

    void clearData() {
        m_datalist->clearData();
    }

    QDataWidget * registerData(ros2::flow::BaseData * data) {
        return m_datalist->registerData(data);
    }

    void unregisterData(ros2::flow::BaseData * data) {
        m_datalist->unregisterData(data);
    }

private:
    QtDataListWidget * m_datalist;
    TerminalComponent * m_terminal;
    QTabWidget * m_tab;
};

}
