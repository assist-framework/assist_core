#pragma once


#include <QtWidgets/QGraphicsScene>
#include <QGraphicsObject>
#include <QtWidgets/QGraphicsObject>
#include <QtCore/QObject>
#include <QGraphicsProxyWidget>
#include <QLabel>
#include <QCheckBox>
#include <QDialog>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QGraphicsDropShadowEffect>
#include <QMenu>
#include <QWidgetAction>
#include <QTreeWidget>
#include <QHeaderView>
#include <QGraphicsSceneContextMenuEvent>
#include <math.h>
#include <iostream>
#include <thread>

#include <ros2/flow/gui/FlowContext.h>
#include <ros2/flow/qt/gui/StyleCollection.h>
#include <ros2/flow/qt/data/InternalDataWidget.h>

namespace ros2::flow::qt::gui {

enum PORT_TYPE {PORT_IN,PORT_OUT,PORT_INVALID};

struct DataPortInfo {
    flow::qt::QDataWidget * graphData;
    PORT_TYPE type;

    DataPortInfo(flow::qt::QDataWidget * gd, PORT_TYPE t) : graphData(gd), type(t) {}
};

class VisualNode : public QGraphicsObject {
    Q_OBJECT
public:
    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

    virtual void moveObject() = 0;

    virtual void resizeObject() = 0;

    virtual void updateDataStatus(FlowData * d) = 0;

    virtual void registerData(FlowData * data) = 0;

    virtual void unRegisterData(FlowData * data)  = 0;

    virtual void updateView() = 0;
};

class Component : public VisualNode {
public:
    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

    Component(FlowObject * object)
    : m_object(object) {
        QFont f;
        f.setBold(true);

        setFlag(QGraphicsItem::ItemDoesntPropagateOpacityToChildren, true);
        setFlag(QGraphicsItem::ItemIsMovable, false);
        setFlag(QGraphicsItem::ItemIsFocusable, true);
        setFlag(QGraphicsItem::ItemIsSelectable, true);
//        setFlag(QGraphicsItem::ItemSendsScenePositionChanges, true);

        setCacheMode( QGraphicsItem::DeviceCoordinateCache );

        setZValue(0);

        m_widget = new flow::qt::InternalDataWidget();

        for (auto it=m_object->getObject()->getDataFields().cbegin();it!=m_object->getObject()->getDataFields().cend();it++) {
            FlowData * fdata = m_object->findData(*it);
            if (fdata==NULL) {
                std::cerr << "CANNOT FIND FLOW DATA IN OBJECT " << std::endl;
                continue;
            }

            flow::qt::QDataWidget * dw = m_widget->registerData(fdata->getData());

            if (fdata->getStatus() == ros2::flow::gui::HIDDEN) dw->hideWidget();
            else if (fdata->getStatus() == ros2::flow::gui::VISIBLE) dw->visibleWidget();
            else if (fdata->getStatus() == ros2::flow::gui::EXPORTED) dw->exportWidget();
        }


        m_proxyWidget = new QGraphicsProxyWidget(this);
        m_proxyWidget->setWidget(m_widget);
        m_proxyWidget->setPreferredWidth(5);
        m_proxyWidget->setOpacity(1.0);
        m_proxyWidget->setFlag(QGraphicsItem::ItemIgnoresParentOpacity);

//        auto effect = new QGraphicsDropShadowEffect;
//        effect->setOffset(4, 4);
//        effect->setBlurRadius(20);
//        effect->setColor(ComponentStyle::ShadowColor);
//        setGraphicsEffect(effect);
        setOpacity(ComponentStyle::Opacity);

//        move(m_object->getPos().x(),m_object->getPos().y());
//        resize(m_object->width(),m_object->height());

//        object->addListener(this);

        m_dialog = NULL;
    }

    virtual ~Component() {
        delete m_widget;
//        delete m_proxyWidget;
//        m_object->removeListener(this);

        if (m_dialog) m_dialog->close();
    }


    void showDialog() {
        if (m_dialog == NULL) {
            m_dialog = new ros2::flow::qt::QtDialogDataWidget(m_object->getObject());
            for (auto it=m_object->getObject()->getDataFields().begin();it!=m_object->getObject()->getDataFields().end();it++) {
                m_dialog->registerData(*it);
            }

            //just to set the point = NULL in case the dialog is close before the delete of the treewidget
            QObject::connect(m_dialog, &QWidget::destroyed, [=]() { m_dialog = NULL; } );
        }

        m_dialog->show();
        m_dialog->setFocus();
    }

    void moveObject() {
        setPos(m_object->getPos()[0],m_object->getPos()[1]);
        updateView();
    }

    void resizeObject() {
        resize(m_object->width(),m_object->height());
        updateView();
    }

    void updateDataStatus(FlowData * d) {
        auto dw = getDataWidget(d);
        if (dw!=NULL) {
            if (d->getStatus() == ros2::flow::gui::HIDDEN) dw->hideWidget();
            else if (d->getStatus() == ros2::flow::gui::VISIBLE) dw->visibleWidget();
            else if (d->getStatus() == ros2::flow::gui::EXPORTED) dw->exportWidget();

            updateView();
        }
    }


    void registerData(FlowData * data) {
        m_widget->registerData(data->getData());
//        resize(m_object->width(),m_object->height());
        updateView();
    }

    void unRegisterData(FlowData * data) {
        m_widget->unregisterData(data->getData());
        //        resize(m_object->width(),m_object->height());
//        resize(m_object->width(),m_object->height());
        updateView();
    }

    void updateView() {
//        resize(m_object->width(),m_object->height());

        double height_empty = captionHeight() + resizeRect().height();

        m_widget->resize(m_object->width() - ComponentStyle::ConnectionPointDiameter*0.5, m_object->height() - height_empty);

        updateConnectionPoints();
        update();
    }





    QString className() const {
        return QString(m_object->getClassName().c_str());
    }

    QString templateName() const {
        return QString(m_object->getTemplateName().c_str());
    }

    QString caption() const {
        if (m_object->getTemplateName().empty()) return className() + QString("\n") + QString(m_object->getName().c_str());
        else return className() + QString("<") + templateName() + QString(">\n") + QString(m_object->getName().c_str());
    }

    double captionWidth() const {
        QFont f;
        f.setBold(true);
        QFontMetrics metrics(f);
        QRectF bbox = metrics.boundingRect(caption());
        QRectF rect_text = metrics.boundingRect(bbox.toRect() , Qt::TextWordWrap, caption());
        //    rect_text.moveCenter(bbox.center());
        return rect_text.width()+ ComponentStyle::Width_space*2.0;
    }

    double captionHeight() const {
        QFont f;
        f.setBold(true);
        QFontMetrics metrics(f);
        QRectF bbox = QRectF(QPointF(0,0),QPointF(m_object->width(),m_object->height()));
        QRectF rect_text = metrics.boundingRect(bbox.toRect() , Qt::TextWordWrap, caption());
        //    rect_text.moveCenter(bbox.center());
        return rect_text.height();
    }

    QRectF boundingRect() const override {
        return QRectF(-ComponentStyle::ConnectionPointDiameter , 0 , m_object->width()+ComponentStyle::ConnectionPointDiameter*1.5 , m_object->height());
    }

    void move(int x,int y) {
        setPos(pos().x()+x,pos().y()+y);

//        updateConnectionPoints();
    }

    void resize(int width,int height) {
        double height_empty = captionHeight() + resizeRect().height();

        m_widget->resize(width - ComponentStyle::ConnectionPointDiameter*0.5,
                         height - height_empty);
    }

    void updateConnectionPoints() {
        //recalculate size of data
        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;

            int y = widget->isVisible() ? widget->y() : -10;

            QPointF local_in = QPointF(-ComponentStyle::ConnectionPointDiameter*0.5,
                                       captionHeight() + y + ComponentStyle::ConnectionPointDiameter*0.5);
            QPointF local_out = QPointF(m_object->width(),
                                        captionHeight() +y + ComponentStyle::ConnectionPointDiameter*0.5);


//            QPointF inP = mapToScene(local_in);
//            QPointF outP = mapToScene(local_out);

            m_object->setGlobalInPortPosition(widget->getData(),Vec2d(local_in.x(),local_in.y()));
            m_object->setGlobalOutPortPosition(widget->getData(),Vec2d(local_out.x(),local_out.y()));
        }
    }


    void recalculateSize(int w, int h) {
        double prevw = m_object->width();
        double prevh = m_object->height();

        double height_empty = captionHeight() + resizeRect().height();

        double height = std::max((double) h, height_empty + m_widget->minimumHeight());
        double width = std::max((double) w, captionWidth());
        width = std::max(width, (double)m_widget->minimumWidth());

        if (prevw == width && prevh == height) return;

        m_object->resize(width,height);
    }

    void drawComponentRect(QPainter* painter) {
        auto color = isSelected()
                ? ComponentStyle::SelectedBoundaryColor
                : ComponentStyle::NormalBoundaryColor;

        QPen p(color, ComponentStyle::PenWidth);
        painter->setPen(p);

//        if (! m_object->serr.empty()) {
//            painter->setBrush(ComponentStyle::ErrorColor);
//        } else if (! m_object->sout.empty()) {
//            painter->setBrush(ComponentStyle::WarningColor);
//        } else {
        QLinearGradient gradient(QPointF(0.0, 0.0),
                                 QPointF(2.0, m_object->height()));

        gradient.setColorAt(0.0, ComponentStyle::GradientColor0);
        gradient.setColorAt(0.03, ComponentStyle::GradientColor1);
        gradient.setColorAt(0.97, ComponentStyle::GradientColor2);
        gradient.setColorAt(1.0, ComponentStyle::GradientColor3);

        painter->setBrush(gradient);
//        }

        double diam = ComponentStyle::ConnectionPointDiameter;
        QRectF boundary( -diam*0.5 , 0, m_object->width()+diam*0.5, m_object->height());

        double const radius = 3.0;

        painter->drawRoundedRect(boundary, radius, radius);
    }

    void drawModelName(QPainter * painter) {
        QFont f = painter->font();
        f.setBold(true);
        painter->setFont(f);

        double diam = ComponentStyle::ConnectionPointDiameter;

        painter->setPen(ComponentStyle::FontColor);
        painter->drawText(QRectF(QPointF(0,0),
                                 QPointF(m_object->width(),captionHeight())), Qt::AlignCenter, caption());

        painter->drawLine(QLine(QPoint(diam*0.5,captionHeight()),
                                QPoint(m_object->width()-diam*0.5,captionHeight())));
    }

    void drawConnectionPoints(QPainter* painter) {
        auto drawPort = [&](flow::qt::QDataWidget * dw, Vec2d pos, PORT_TYPE inout) {
//            QPointF p = portScenePosition(port);
            QString id(dw->getValueTypeString().c_str());

            painter->setBrush(ComponentStyle::normalColor(id));
            //    painter->drawEllipse(p,diameter,diameter);
            double const diam = ComponentStyle::ConnectionPointDiameter;

            QRectF rect(0,0,diam,diam);
            rect.moveCenter(QPointF(pos[0],pos[1]));
            painter->drawEllipse(rect);
            painter->setPen(ComponentStyle::FontColor);

            if (inout == PORT_IN) painter->drawText(rect,Qt::AlignCenter, ">");
            else if (inout == PORT_OUT) painter->drawText(rect,Qt::AlignCenter, ">");

    //        QString s = QString(port->getName().c_str());
    //        auto rect = metrics.boundingRect(s);

    //        QPointF l;
    //        if (port->getSide() == PortType::LEFT) l.setX(p.x() + 15.0);
    //        else l.setX(p.x() - 15.0 - rect.width());

    //        l.setY(p.y() + rect.height() / 4.0);
    //        painter->drawText(l, s);
        };

        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;
//            if (! widget->isVisible()) continue;

            if (widget->getData()->hasOption(flow::DataOption::IN)) {
                drawPort(widget,m_object->getInPos(widget->getData()),PORT_IN);
            }

            if (widget->getData()->hasOption(flow::DataOption::OUT)) {
                drawPort(widget,m_object->getOutPos(widget->getData()),PORT_OUT);
            }
        }
    }

    DataPortInfo getDataPortAt(QPointF pos) {
        double const tolerance = 1 * ComponentStyle::ConnectionPointDiameter;

        Vec2d p(pos.x(),pos.y());

        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;
            if (! widget->isVisible()) continue;

            Vec2d global = m_object->getPos();

            if (widget->getData()->hasOption(flow::DataOption::IN)) {
                Vec2d pin = global+ m_object->getInPos(widget->getData());

                Vec2d diffi = p - pin;
                double  distancei = std::sqrt(diffi.dot(diffi));
                if (distancei < tolerance) {
                    return DataPortInfo(widget,PORT_IN);
    //                res.pos = mapToScene(widget->getInputPosition());
                }
            }

            if (widget->getData()->hasOption(flow::DataOption::OUT)) {
                Vec2d pout = global+ m_object->getOutPos(widget->getData());

                Vec2d diffo = p - pout;
                auto  distanceo = std::sqrt(diffo.dot(diffo));
                if (distanceo < tolerance) {
                    return DataPortInfo(widget,PORT_OUT);
    //                res.pos = mapToScene(widget->getOutputPosition());
                }
            }
        }

        return DataPortInfo(NULL,PORT_INVALID);
    }


    QRect resizeRect() const {
        double const diam = ComponentStyle::ConnectionPointDiameter*0.8;

        QRectF rect(0,0, diam,diam);
        rect.moveCenter(QPointF(m_object->width() - ComponentStyle::ConnectionPointDiameter - 5,m_object->height() - ComponentStyle::ConnectionPointDiameter * 0.5 - 5));
        return rect.toRect();
    }


    QRect terminalRect() const {
        double const diam = ComponentStyle::ConnectionPointDiameter*0.8;

        QRectF rect(0,0, diam,diam);
        rect.moveCenter(QPointF(m_object->width() - ComponentStyle::ConnectionPointDiameter - 5,ComponentStyle::ConnectionPointDiameter * 0.5 + 5));
        return rect.toRect();
    }

    void paint(QPainter * painter, QStyleOptionGraphicsItem const* option, QWidget* ) override {
        painter->setClipRect(option->exposedRect);

        recalculateSize(m_object->width(),m_object->height());

        drawComponentRect(painter);

        drawConnectionPoints(painter);

        drawModelName(painter);

        painter->setBrush(Qt::gray);
        painter->drawEllipse(resizeRect());

        if (m_object->hasErr()) {
            painter->setBrush(ComponentStyle::ErrorColor);
            painter->drawEllipse(terminalRect());
        } else if (m_object->hasWarn()) {
            painter->setBrush(ComponentStyle::WarningColor);
            painter->drawEllipse(terminalRect());
        }

        m_proxyWidget->setPos(QPoint(0,captionHeight()));
    }

    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {
        m_clickPos = event->pos();

        double const tolerance = 1.1 * ComponentStyle::ConnectionPointDiameter;

        QPointF p_re = resizeRect().center() - m_clickPos;
        auto  d_re = std::sqrt(QPointF::dotProduct(p_re, p_re));
        if (d_re < tolerance) {
            m_resizing = true;
            m_moving = false;
            setCursor(QCursor(Qt::SizeFDiagCursor));
            return;
        }

        if (event->pos().y() <= captionHeight()) {
            m_moving = true;
            m_resizing = false;
            return;
        }

        m_resizing = false;
        m_moving = false;

        QGraphicsObject::mousePressEvent(event);
    }

    void mouseReleaseEvent(QGraphicsSceneMouseEvent * event) override {
        m_moving = false;
        m_resizing = false;
        setCursor(QCursor());

        QGraphicsObject::mouseReleaseEvent(event);
    }

    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override {
        flow::qt::QDataWidget * dw = m_widget->getDataAt(event->pos().x(),event->pos().y() - captionHeight());
        if (dw != NULL) {
            FlowData * fd = m_object->findData(dw->getData());
            if (fd == NULL) return;

            fd->switchStatus();
        } else showDialog();
    }

    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override {
        if (m_moving) { // no port ==> resizing
            QPointF d = event->pos() - m_clickPos;

            Vec2d difference(d.x(),d.y());

            m_object->move(m_object->getPos() + difference);
        } else if (m_resizing) { // no port ==> resizing
            setCursor(QCursor(Qt::SizeFDiagCursor));
            QPointF difference = event->pos() - m_clickPos;

            recalculateSize(m_object->width()+difference.x(),
                            m_object->height()+difference.y());

            m_clickPos = event->pos();
        }
    }

    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override {
        QMenu modelMenu;

//        auto skipText = QStringLiteral("skip me");

        //Add result treeview to the context menu
        auto *treeView = new QTreeWidget(&modelMenu);
        treeView->header()->close();

        auto *treeViewAction = new QWidgetAction(&modelMenu);
        treeViewAction->setDefaultWidget(treeView);

        modelMenu.addAction(treeViewAction);


        //Specific class added in the menu collecting the name and template of component parsed from the factory
        class TreeWidgetDataItem : public QTreeWidgetItem {
        public :
            TreeWidgetDataItem(FlowData * w, QTreeWidget * parent)
            : QTreeWidgetItem(parent)
            , m_dataFlow(w) {
                if (w->getStatus() == ros2::flow::gui::HIDDEN) setCheckState(0,Qt::Unchecked);
                else setCheckState(0,Qt::Checked);
            }

            FlowData * m_dataFlow;
        };

        //Place the data in the correct list
        for (auto it=m_object->getObject()->getDataFields().cbegin();it!=m_object->getObject()->getDataFields().cend();it++) {
            FlowData * d = m_object->findData(*it);

            QString name(d->getName().c_str());

            auto dataselect = new TreeWidgetDataItem(d, treeView);
            dataselect->setText(0, name);
            dataselect->setData(0, Qt::UserRole, name);
        }

        treeView->collapseAll();

        connect(treeView, &QTreeWidget::itemChanged, [&](QTreeWidgetItem *item, int){
            if (TreeWidgetDataItem * tdw = dynamic_cast<TreeWidgetDataItem *>(item)) {
                if (tdw->checkState(0) == Qt::Checked) tdw->m_dataFlow->setStatus(ros2::flow::gui::EXPORTED);
                else tdw->m_dataFlow->setStatus(ros2::flow::gui::HIDDEN);
            }
        });

        modelMenu.exec(event->screenPos());
    }



    flow::qt::QDataWidget * getDataWidget(FlowData * data) {
        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;

            if (widget->getData() == data->getData())
                return widget;
        }
        return NULL;
    }

    flow::qt::QDataWidget * getDataWidget(std::string name) {
        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;

            if (widget->getName() == name)
                return widget;
        }
        return NULL;
    }

    FlowObject * getObject() {
        return m_object;
    }

    const std::set<flow::qt::QDataWidget *> & getDataWidgets() {
        return m_widget->getDataWidgets();
    }

    flow::qt::InternalDataWidget * internalWidget() {
        return m_widget;
    }


private:
    FlowObject * m_object;

    bool m_moving;
    bool m_resizing;
    QPointF m_clickPos;

    flow::qt::InternalDataWidget * m_widget;

    ros2::flow::qt::QtDialogDataWidget * m_dialog;


    // either nullptr or owned by parent QGraphicsItem
    QGraphicsProxyWidget * m_proxyWidget;


};




class TaskNode : public VisualNode {
public:
    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

    TaskNode(FlowObject * object)
    : m_object(object) {
        QFont f;
        f.setBold(true);

        setFlag(QGraphicsItem::ItemDoesntPropagateOpacityToChildren, true);
        setFlag(QGraphicsItem::ItemIsMovable, false);
        setFlag(QGraphicsItem::ItemIsFocusable, true);
        setFlag(QGraphicsItem::ItemIsSelectable, true);
//        setFlag(QGraphicsItem::ItemSendsScenePositionChanges, true);

        setCacheMode( QGraphicsItem::DeviceCoordinateCache );

        setZValue(0);

        m_widget = new flow::qt::InternalDataWidget();

        for (auto it=m_object->getObject()->getDataFields().cbegin();it!=m_object->getObject()->getDataFields().cend();it++) {
            FlowData * fdata = m_object->findData(*it);
            if (fdata==NULL) {
                std::cerr << "CANNOT FIND FLOW DATA IN OBJECT " << std::endl;
                continue;
            }

            flow::qt::QDataWidget * dw = m_widget->registerData(fdata->getData());

            if (fdata->getStatus() == ros2::flow::gui::HIDDEN) dw->hideWidget();
            else if (fdata->getStatus() == ros2::flow::gui::VISIBLE) dw->visibleWidget();
            else if (fdata->getStatus() == ros2::flow::gui::EXPORTED) dw->exportWidget();
        }


        m_proxyWidget = new QGraphicsProxyWidget(this);
        m_proxyWidget->setWidget(m_widget);
        m_proxyWidget->setPreferredWidth(5);
        m_proxyWidget->setOpacity(1.0);
        m_proxyWidget->setFlag(QGraphicsItem::ItemIgnoresParentOpacity);

//        auto effect = new QGraphicsDropShadowEffect;
//        effect->setOffset(4, 4);
//        effect->setBlurRadius(20);
//        effect->setColor(ComponentStyle::ShadowColor);
//        setGraphicsEffect(effect);
        setOpacity(ComponentStyle::Opacity);

//        move(m_object->getPos().x(),m_object->getPos().y());
//        resize(m_object->width(),m_object->height());

//        object->addListener(this);

        m_dialog = NULL;
    }

    virtual ~TaskNode() {
        delete m_widget;
//        delete m_proxyWidget;
//        m_object->removeListener(this);

        if (m_dialog) m_dialog->close();
    }


    void showDialog() {
        if (m_dialog == NULL) {
            m_dialog = new ros2::flow::qt::QtDialogDataWidget(m_object->getObject());
            for (auto it=m_object->getObject()->getDataFields().begin();it!=m_object->getObject()->getDataFields().end();it++) {
                m_dialog->registerData(*it);
            }

            //just to set the point = NULL in case the dialog is close before the delete of the treewidget
            QObject::connect(m_dialog, &QWidget::destroyed, [=]() { m_dialog = NULL; } );
        }

        m_dialog->show();
        m_dialog->setFocus();
    }

    void moveObject() {
        setPos(m_object->getPos()[0],m_object->getPos()[1]);
        updateView();
    }

    void resizeObject() {
        resize(m_object->width(),m_object->height());
        updateView();
    }

    void updateDataStatus(FlowData * d) {
        auto dw = getDataWidget(d);
        if (dw!=NULL) {
            if (d->getStatus() == ros2::flow::gui::HIDDEN) dw->hideWidget();
            else if (d->getStatus() == ros2::flow::gui::VISIBLE) dw->visibleWidget();
            else if (d->getStatus() == ros2::flow::gui::EXPORTED) dw->exportWidget();

            updateView();
        }
    }


    void registerData(FlowData * data) {
        m_widget->registerData(data->getData());
//        resize(m_object->width(),m_object->height());
        updateView();
    }

    void unRegisterData(FlowData * data) {
        m_widget->unregisterData(data->getData());
        //        resize(m_object->width(),m_object->height());
//        resize(m_object->width(),m_object->height());
        updateView();
    }

    void updateView() {
//        resize(m_object->width(),m_object->height());

        double height_empty = captionHeight() + resizeRect().height();

        m_widget->resize(m_object->width() - ComponentStyle::ConnectionPointDiameter*0.5, m_object->height() - height_empty);

        updateConnectionPoints();
        update();
    }





    QString className() const {
        return QString(m_object->getClassName().c_str());
    }

    QString templateName() const {
        return QString(m_object->getTemplateName().c_str());
    }

    QString caption() const {
        if (m_object->getTemplateName().empty()) return className() + QString("\n") + QString(m_object->getName().c_str());
        else return className() + QString("<") + templateName() + QString(">\n") + QString(m_object->getName().c_str());
    }

    double captionWidth() const {
        QFont f;
        f.setBold(true);
        QFontMetrics metrics(f);
        QRectF bbox = metrics.boundingRect(caption());
        QRectF rect_text = metrics.boundingRect(bbox.toRect() , Qt::TextWordWrap, caption());
        //    rect_text.moveCenter(bbox.center());
        return rect_text.width()+ ComponentStyle::Width_space*2.0;
    }

    double captionHeight() const {
        QFont f;
        f.setBold(true);
        QFontMetrics metrics(f);
        QRectF bbox = QRectF(QPointF(0,0),QPointF(m_object->width(),m_object->height()));
        QRectF rect_text = metrics.boundingRect(bbox.toRect() , Qt::TextWordWrap, caption());
        //    rect_text.moveCenter(bbox.center());
        return rect_text.height();
    }

    QRectF boundingRect() const override {
        return QRectF(-ComponentStyle::ConnectionPointDiameter , 0 , m_object->width()+ComponentStyle::ConnectionPointDiameter*1.5 , m_object->height());
    }

    void move(int x,int y) {
        setPos(pos().x()+x,pos().y()+y);

//        updateConnectionPoints();
    }

    void resize(int width,int height) {
        double height_empty = captionHeight() + resizeRect().height();

        m_widget->resize(width - ComponentStyle::ConnectionPointDiameter*0.5,
                         height - height_empty);
    }

    void updateConnectionPoints() {
        //recalculate size of data
        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;

            int y = widget->isVisible() ? widget->y() : -10;

            QPointF local_in = QPointF(-ComponentStyle::ConnectionPointDiameter*0.5,
                                       captionHeight() + y + ComponentStyle::ConnectionPointDiameter*0.5);
            QPointF local_out = QPointF(m_object->width(),
                                        captionHeight() +y + ComponentStyle::ConnectionPointDiameter*0.5);


//            QPointF inP = mapToScene(local_in);
//            QPointF outP = mapToScene(local_out);

            m_object->setGlobalInPortPosition(widget->getData(),Vec2d(local_in.x(),local_in.y()));
            m_object->setGlobalOutPortPosition(widget->getData(),Vec2d(local_out.x(),local_out.y()));
        }
    }


    void recalculateSize(int w, int h) {
        double prevw = m_object->width();
        double prevh = m_object->height();

        double height_empty = captionHeight() + resizeRect().height();

        double height = std::max((double) h, height_empty + m_widget->minimumHeight());
        double width = std::max((double) w, captionWidth());
        width = std::max(width, (double)m_widget->minimumWidth());

        if (prevw == width && prevh == height) return;

        m_object->resize(width,height);
    }

    void drawComponentRect(QPainter* painter) {
        auto color = isSelected()
                ? ComponentStyle::SelectedBoundaryColor
                : ComponentStyle::NormalBoundaryColor;

        QPen p(color, ComponentStyle::PenWidth);
        painter->setPen(p);

//        if (! m_object->serr.empty()) {
//            painter->setBrush(ComponentStyle::ErrorColor);
//        } else if (! m_object->sout.empty()) {
//            painter->setBrush(ComponentStyle::WarningColor);
//        } else {
        QLinearGradient gradient(QPointF(0.0, 0.0),
                                 QPointF(2.0, m_object->height()));

        gradient.setColorAt(0.0, ComponentStyle::SelectedBoundaryColor);
        gradient.setColorAt(0.03, ComponentStyle::ErrorColor);
        gradient.setColorAt(0.97, ComponentStyle::WarningColor);
        gradient.setColorAt(1.0, ComponentStyle::GradientColor3);

        painter->setBrush(gradient);
//        }

        double diam = ComponentStyle::ConnectionPointDiameter;
        QRectF boundary( -diam*0.5 , 0, m_object->width()+diam*0.5, m_object->height());

        double const radius = 3.0;

        painter->drawRoundedRect(boundary, radius, radius);
    }

    void drawModelName(QPainter * painter) {
        QFont f = painter->font();
        f.setBold(true);
        painter->setFont(f);

        double diam = ComponentStyle::ConnectionPointDiameter;

        painter->setPen(ComponentStyle::FontColor);
        painter->drawText(QRectF(QPointF(0,0),
                                 QPointF(m_object->width(),captionHeight())), Qt::AlignCenter, caption());

        painter->drawLine(QLine(QPoint(diam*0.5,captionHeight()),
                                QPoint(m_object->width()-diam*0.5,captionHeight())));
    }

    void drawConnectionPoints(QPainter* painter) {
        auto drawPort = [&](flow::qt::QDataWidget * dw, Vec2d pos, PORT_TYPE inout) {
//            QPointF p = portScenePosition(port);
            QString id(dw->getValueTypeString().c_str());

            painter->setBrush(ComponentStyle::normalColor(id));
            //    painter->drawEllipse(p,diameter,diameter);
            double const diam = ComponentStyle::ConnectionPointDiameter;

            QRectF rect(0,0,diam,diam);
            rect.moveCenter(QPointF(pos[0],pos[1]));
            painter->drawEllipse(rect);
            painter->setPen(ComponentStyle::FontColor);

            if (inout == PORT_IN) painter->drawText(rect,Qt::AlignCenter, ">");
            else if (inout == PORT_OUT) painter->drawText(rect,Qt::AlignCenter, ">");

    //        QString s = QString(port->getName().c_str());
    //        auto rect = metrics.boundingRect(s);

    //        QPointF l;
    //        if (port->getSide() == PortType::LEFT) l.setX(p.x() + 15.0);
    //        else l.setX(p.x() - 15.0 - rect.width());

    //        l.setY(p.y() + rect.height() / 4.0);
    //        painter->drawText(l, s);
        };

        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;
//            if (! widget->isVisible()) continue;

            if (widget->getData()->hasOption(flow::DataOption::IN)) {
                drawPort(widget,m_object->getInPos(widget->getData()),PORT_IN);
            }

            if (widget->getData()->hasOption(flow::DataOption::OUT)) {
                drawPort(widget,m_object->getOutPos(widget->getData()),PORT_OUT);
            }
        }
    }

    DataPortInfo getDataPortAt(QPointF pos) {
        double const tolerance = 1 * ComponentStyle::ConnectionPointDiameter;

        Vec2d p(pos.x(),pos.y());

        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;
            if (! widget->isVisible()) continue;

            Vec2d global = m_object->getPos();

            if (widget->getData()->hasOption(flow::DataOption::IN)) {
                Vec2d pin = global+ m_object->getInPos(widget->getData());

                Vec2d diffi = p - pin;
                double  distancei = std::sqrt(diffi.dot(diffi));
                if (distancei < tolerance) {
                    return DataPortInfo(widget,PORT_IN);
    //                res.pos = mapToScene(widget->getInputPosition());
                }
            }

            if (widget->getData()->hasOption(flow::DataOption::OUT)) {
                Vec2d pout = global+ m_object->getOutPos(widget->getData());

                Vec2d diffo = p - pout;
                auto  distanceo = std::sqrt(diffo.dot(diffo));
                if (distanceo < tolerance) {
                    return DataPortInfo(widget,PORT_OUT);
    //                res.pos = mapToScene(widget->getOutputPosition());
                }
            }
        }

        return DataPortInfo(NULL,PORT_INVALID);
    }


    QRect resizeRect() const {
        double const diam = ComponentStyle::ConnectionPointDiameter*0.8;

        QRectF rect(0,0, diam,diam);
        rect.moveCenter(QPointF(m_object->width() - ComponentStyle::ConnectionPointDiameter - 5,m_object->height() - ComponentStyle::ConnectionPointDiameter * 0.5 - 5));
        return rect.toRect();
    }


    QRect terminalRect() const {
        double const diam = ComponentStyle::ConnectionPointDiameter*0.8;

        QRectF rect(0,0, diam,diam);
        rect.moveCenter(QPointF(m_object->width() - ComponentStyle::ConnectionPointDiameter - 5,ComponentStyle::ConnectionPointDiameter * 0.5 + 5));
        return rect.toRect();
    }

    void paint(QPainter * painter, QStyleOptionGraphicsItem const* option, QWidget* ) override {
        painter->setClipRect(option->exposedRect);

        recalculateSize(m_object->width(),m_object->height());

        drawComponentRect(painter);

        drawConnectionPoints(painter);

        drawModelName(painter);

        painter->setBrush(Qt::gray);
        painter->drawEllipse(resizeRect());

        if (m_object->hasErr()) {
            painter->setBrush(ComponentStyle::ErrorColor);
            painter->drawEllipse(terminalRect());
        } else if (m_object->hasWarn()) {
            painter->setBrush(ComponentStyle::WarningColor);
            painter->drawEllipse(terminalRect());
        }

        m_proxyWidget->setPos(QPoint(0,captionHeight()));
    }

    void mousePressEvent(QGraphicsSceneMouseEvent *event) override {
        m_clickPos = event->pos();

        double const tolerance = 1.1 * ComponentStyle::ConnectionPointDiameter;

        QPointF p_re = resizeRect().center() - m_clickPos;
        auto  d_re = std::sqrt(QPointF::dotProduct(p_re, p_re));
        if (d_re < tolerance) {
            m_resizing = true;
            m_moving = false;
            setCursor(QCursor(Qt::SizeFDiagCursor));
            return;
        }

        if (event->pos().y() <= captionHeight()) {
            m_moving = true;
            m_resizing = false;
            return;
        }

        m_resizing = false;
        m_moving = false;

        QGraphicsObject::mousePressEvent(event);
    }

    void mouseReleaseEvent(QGraphicsSceneMouseEvent * event) override {
        m_moving = false;
        m_resizing = false;
        setCursor(QCursor());

        QGraphicsObject::mouseReleaseEvent(event);
    }

    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override {
        flow::qt::QDataWidget * dw = m_widget->getDataAt(event->pos().x(),event->pos().y() - captionHeight());
        if (dw != NULL) {
            FlowData * fd = m_object->findData(dw->getData());
            if (fd == NULL) return;

            fd->switchStatus();
        } else showDialog();
    }

    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override {
        if (m_moving) { // no port ==> resizing
            QPointF d = event->pos() - m_clickPos;

            Vec2d difference(d.x(),d.y());

            m_object->move(m_object->getPos() + difference);
        } else if (m_resizing) { // no port ==> resizing
            setCursor(QCursor(Qt::SizeFDiagCursor));
            QPointF difference = event->pos() - m_clickPos;

            recalculateSize(m_object->width()+difference.x(),
                            m_object->height()+difference.y());

            m_clickPos = event->pos();
        }
    }

    void contextMenuEvent(QGraphicsSceneContextMenuEvent *event) override {
        QMenu modelMenu;

//        auto skipText = QStringLiteral("skip me");

        //Add result treeview to the context menu
        auto *treeView = new QTreeWidget(&modelMenu);
        treeView->header()->close();

        auto *treeViewAction = new QWidgetAction(&modelMenu);
        treeViewAction->setDefaultWidget(treeView);

        modelMenu.addAction(treeViewAction);


        //Specific class added in the menu collecting the name and template of component parsed from the factory
        class TreeWidgetDataItem : public QTreeWidgetItem {
        public :
            TreeWidgetDataItem(FlowData * w, QTreeWidget * parent)
            : QTreeWidgetItem(parent)
            , m_dataFlow(w) {
                if (w->getStatus() == ros2::flow::gui::HIDDEN) setCheckState(0,Qt::Unchecked);
                else setCheckState(0,Qt::Checked);
            }

            FlowData * m_dataFlow;
        };

        //Place the data in the correct list
        for (auto it=m_object->getObject()->getDataFields().cbegin();it!=m_object->getObject()->getDataFields().cend();it++) {
            FlowData * d = m_object->findData(*it);

            QString name(d->getName().c_str());

            auto dataselect = new TreeWidgetDataItem(d, treeView);
            dataselect->setText(0, name);
            dataselect->setData(0, Qt::UserRole, name);
        }

        treeView->collapseAll();

        connect(treeView, &QTreeWidget::itemChanged, [&](QTreeWidgetItem *item, int){
            if (TreeWidgetDataItem * tdw = dynamic_cast<TreeWidgetDataItem *>(item)) {
                if (tdw->checkState(0) == Qt::Checked) tdw->m_dataFlow->setStatus(ros2::flow::gui::EXPORTED);
                else tdw->m_dataFlow->setStatus(ros2::flow::gui::HIDDEN);
            }
        });

        modelMenu.exec(event->screenPos());
    }



    flow::qt::QDataWidget * getDataWidget(FlowData * data) {
        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;

            if (widget->getData() == data->getData())
                return widget;
        }
        return NULL;
    }

    flow::qt::QDataWidget * getDataWidget(std::string name) {
        for (auto it=m_widget->getDataWidgets().cbegin();it!=m_widget->getDataWidgets().cend();it++) {
            flow::qt::QDataWidget * widget = *it;

            if (widget->getName() == name)
                return widget;
        }
        return NULL;
    }

    FlowObject * getObject() {
        return m_object;
    }

    const std::set<flow::qt::QDataWidget *> & getDataWidgets() {
        return m_widget->getDataWidgets();
    }

    flow::qt::InternalDataWidget * internalWidget() {
        return m_widget;
    }


private:
    FlowObject * m_object;

    bool m_moving;
    bool m_resizing;
    QPointF m_clickPos;

    flow::qt::InternalDataWidget * m_widget;

    ros2::flow::qt::QtDialogDataWidget * m_dialog;


    // either nullptr or owned by parent QGraphicsItem
    QGraphicsProxyWidget * m_proxyWidget;


};

}
