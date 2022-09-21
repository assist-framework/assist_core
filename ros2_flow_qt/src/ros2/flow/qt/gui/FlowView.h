#pragma once

#include <QtWidgets/QGraphicsView>
#include <QtWidgets/QMenu>
#include <QAction>
#include <QWidgetAction>
#include <QTreeWidget>
#include <QHeaderView>
#include <QtWidgets/QFileDialog>
#include <QDir>
#include <QFile>
#include <QLineEdit>

#include <ros2/flow/gui/FlowContext.h>
#include <ros2/flow/qt/gui/Component.h>
#include <ros2/flow/qt/gui/StyleCollection.h>
#include <ros2/flow/qt/gui/Connection.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/Task.h>

namespace ros2::flow::qt::gui {

class FlowView : public QGraphicsView {
       Q_OBJECT
public:

    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

    FlowView(FlowContext * ctx, QWidget * parent)
    : QGraphicsView(parent)
    , m_context(ctx)
    , m_grabIn(NULL,PORT_INVALID) {
        QGraphicsView::setScene(new QGraphicsScene);

//        setRenderHint(QPainter::NonCosmeticDefaultPen);
        setViewportUpdateMode(QGraphicsView::NoViewportUpdate);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setCacheMode(QGraphicsView::CacheBackground);


        QAction* deleteSelectionAction;
        deleteSelectionAction = new QAction(QStringLiteral("Delete Selection"), this);
        deleteSelectionAction->setShortcut(Qt::Key_Delete);
        connect(deleteSelectionAction, &QAction::triggered, this, &FlowView::deleteSelectedComponents);
        addAction(deleteSelectionAction);

        m_grabIn = DataPortInfo(NULL,PORT_INVALID);
        m_creating = false;
    }

    virtual ~FlowView() {
        scene()->clear();
        delete scene();
    }

    inline void objectMoved(FlowObject * obj) {
        auto it = m_components.find(obj->getObject());
        if (it==m_components.cend()) return;

        it->second->moveObject();
    }

    inline void objectResized(FlowObject * obj) {
        auto it = m_components.find(obj->getObject());
        if (it==m_components.cend()) return;

        it->second->resizeObject();
    }

    inline void dataStatusChanged(FlowData * d) {
        auto it = m_components.find(d->getObject()->getObject());
        if (it==m_components.cend()) return;

        it->second->updateDataStatus(d);
    }

    inline void dataRegistered(FlowData * d) {
        auto it = m_components.find(d->getObject()->getObject());
        if (it==m_components.cend()) return;

        it->second->registerData(d);
    }

    inline void dataUnRegistered(FlowData * d) {
        auto it = m_components.find(d->getObject()->getObject());
        if (it==m_components.cend()) return;

        it->second->unRegisterData(d);
    }

    inline void objectUpdate(FlowObject * obj) {
        auto it = m_components.find(obj->getObject());
        if (it==m_components.cend()) return;

        it->second->updateView();
    }

    inline void objectCreated(FlowObject * obj) {
        if (dynamic_cast<flow::BaseTask*>(obj->getObject())) {
            TaskNode * c = new TaskNode(obj);
            m_components[obj->getObject()] = c;
            scene()->addItem(c);
        } else {
            Component * c = new Component(obj);
            m_components[obj->getObject()] = c;
            scene()->addItem(c);
        }

        if (m_creating) {
            obj->move(Vec2d(m_clickPos.x(),m_clickPos.y()));
            m_creating = false;
        }
    }

    inline void objectDeleted(FlowObject * obj) {
        auto it = m_components.find(obj->getObject());
        if (it==m_components.end()) {
            std::cerr << "Error component not found" << std::endl;
            return;
        }

        delete it->second;
        m_components.erase(it);
    }

    void connectionCreated(FlowData * src,FlowData * dst) {
        scene()->addItem(new Connection(src,dst));
    }

    void connectionDeleted(FlowData * src,FlowData * dst) {
        for (QGraphicsItem * item : scene()->items()) {
            if (Connection * c = dynamic_cast<Connection *>(item)) {
                if (c->getInput()==src && c->getOutput()==dst) {
                    delete c;
                    return;
                } else if (c->getInput()==dst && c->getOutput()==src) {
                    delete c;
                    return;
                }
            }
        }
    }

    void setSceneView(const QTransform & T, const QRectF & R) {
        setTransform(T);
        setSceneRect(R);
    }

    void deleteSelectedComponents() {
        for (QGraphicsItem * item : scene()->selectedItems()) {
            if (Component * c = dynamic_cast<Component *>(item)) {
                m_context->do_model_deleteObject(c->getObject()->getObject());
            } else if (Connection * c = dynamic_cast<Connection *>(item)) {
                m_context->do_model_disconnect(c->getInput()->getData(), c->getOutput()->getData());
            }
        }
    }

    void createConnection(DataPortInfo in, DataPortInfo out) {
        if (in.type == PORT_INVALID) return;
        if (out.type == PORT_INVALID) return;
        if (in.type == out.type) return;
        if (in.graphData == out.graphData) return;

        if (in.type == PORT_OUT) {
            createConnection(out,in); // swith connection
            return;
        }

        m_context->do_model_connect(out.graphData->getData(), in.graphData->getData());
    }

    void mousePressEvent(QMouseEvent *event) override {
        if (event->button() == Qt::LeftButton) {
            m_clickPos = mapToScene(event->pos());
            m_grabIn = grabPort(m_clickPos);
            if (m_grabIn.type != PORT_INVALID)
                m_path = Connection::cubicPath(m_clickPos,mapToScene(event->pos()));
        } else {
            m_grabIn = DataPortInfo(NULL,PORT_INVALID);
        }

        QGraphicsView::mousePressEvent(event);
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        DataPortInfo pout = grabPort(mapToScene((event->pos())));
        createConnection(m_grabIn,pout);

        m_grabIn = DataPortInfo(NULL,PORT_INVALID);

        setCursor(QCursor());
        QGraphicsView::mouseReleaseEvent(event);
    }

    void wheelEvent(QWheelEvent *event) override {
        QPoint pos = event->pos();
        if (locateComponentAt(mapToScene(pos))) {
            QGraphicsView::wheelEvent(event);
            return;
        }

        QPoint delta = event->angleDelta();

        const double max = 100.0;
        const double speed = 0.1;

        double step = delta.y();
        if (step < -max) step = -max;
        else if (step > max) step = max;

        double factor = 1.0 + step / (max / speed);
        if (factor == 0.0) return;

        scale(factor, factor);
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (m_grabIn.type == PORT_IN) {
             m_path = Connection::cubicPath(m_clickPos,mapToScene(event->pos()));
        } else if (m_grabIn.type == PORT_OUT) {
            m_path = Connection::cubicPath(mapToScene(event->pos()),m_clickPos);
        } else if (scene()->mouseGrabberItem() == nullptr && event->buttons() == Qt::LeftButton) {
            QPointF difference = m_clickPos - mapToScene(event->pos());
            setSceneRect(sceneRect().translated(difference.x(), difference.y()));
            setDragMode(QGraphicsView::ScrollHandDrag);
        } else {
            setDragMode(QGraphicsView::NoDrag);
            QGraphicsView::mouseMoveEvent(event);
        }
    }

    void drawForeground(QPainter* painter, const QRectF& r) override {
//        std::cout << ">" << std::this_thread::get_id() << " drawForeground paint " << std::endl;

        if (m_grabIn.type != PORT_INVALID) {
            QPen p;
            p.setWidth(ConnectionStyle::LineWidth);
            p.setColor(ConnectionStyle::NormalColor);
            painter->setPen(p);
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(m_path);
        }

        QGraphicsView::drawForeground(painter, r);

//        std::cout << "<" << std::this_thread::get_id() << " drawForeground paint " << std::endl;
    }

    void drawBackground(QPainter* painter, const QRectF& r) override {
//        std::cout << ">" << std::this_thread::get_id() << " drawBackground paint " << std::endl;

        auto drawGrid = [&](double gridStep) {
            QRect   windowRect = rect();
            QPointF tl = mapToScene(windowRect.topLeft());
            QPointF br = mapToScene(windowRect.bottomRight());

            double left   = std::floor(tl.x() / gridStep - 0.5);
            double right  = std::floor(br.x() / gridStep + 1.0);
            double bottom = std::floor(tl.y() / gridStep - 0.5);
            double top    = std::floor(br.y() / gridStep + 1.0);

            // vertical lines
            for (int xi = int(left); xi <= int(right); ++xi)
            {
                QLineF line(xi * gridStep, bottom * gridStep,
                            xi * gridStep, top * gridStep );

                painter->drawLine(line);
            }

            // horizontal lines
            for (int yi = int(bottom); yi <= int(top); ++yi)
            {
                QLineF line(left * gridStep, yi * gridStep,
                            right * gridStep, yi * gridStep );
                painter->drawLine(line);
            }
        };

        setBackgroundBrush(GridStyle::BackgroundColor);

        QGraphicsView::drawBackground(painter, r);

        QPen pfine(GridStyle::FineGridColor, 1.0);
        painter->setPen(pfine);
        drawGrid(15);

        QPen p(GridStyle::CoarseGridColor, 1.0);
        painter->setPen(p);
        drawGrid(150);

//        std::cout << "<" << std::this_thread::get_id() << " drawBackground paint " << std::endl;
    }

    //Specific class added in the menu collecting the name and template of component parsed from the factory
    class TreeWidgetCreatorItem : public QTreeWidgetItem {
    public :
        TreeWidgetCreatorItem(std::string typeName, std::string templateName, QTreeWidgetItem * parent)
        : QTreeWidgetItem(parent)
        , m_typeName(typeName)
        , m_templateName(templateName) {}

        std::string m_typeName;
        std::string m_templateName;
    };

    struct ClassInfo {
        std::string className;
        std::string templateName;
        std::string namespaceName;
    };

    void getFactoryMap(std::vector<ClassInfo> & factory) {
        std::vector<flow::ObjectFactory::ClassEntry::SPtr> entries;
        flow::ObjectFactory::getInstance()->getAllEntries(entries);

        for (unsigned i=0;i<entries.size();i++) {
            flow::ObjectFactory::ClassEntry::SPtr entry = entries[i];

            for (auto it=entry->creatorMap.cbegin();it!=entry->creatorMap.cend();it++) {
                ClassInfo info;
                info.namespaceName = it->second->getClass()->namespaceName;
                info.className = it->second->getClass()->className;
                info.templateName = it->second->getClass()->templateName;
                factory.push_back(info);
            }
        }
    }

    void contextMenuEvent(QContextMenuEvent *event) override {
        if (QGraphicsItem * item = itemAt(event->pos())) {
            if (dynamic_cast<Component*>(item)) {
                QGraphicsView::contextMenuEvent(event);
                return;
            }
        }

        QMenu modelMenu;

        auto skipText = QStringLiteral("skip me");

        //Add filterbox to the context menu
        auto *txtBox = new QLineEdit(&modelMenu);

        txtBox->setPlaceholderText(QStringLiteral("Filter"));
        txtBox->setClearButtonEnabled(true);

        auto *txtBoxAction = new QWidgetAction(&modelMenu);
        txtBoxAction->setDefaultWidget(txtBox);

        modelMenu.addAction(txtBoxAction);

        //Add result treeview to the context menu
        auto *treeView = new QTreeWidget(&modelMenu);
        treeView->header()->close();

        auto *treeViewAction = new QWidgetAction(&modelMenu);
        treeViewAction->setDefaultWidget(treeView);

        modelMenu.addAction(treeViewAction);

        QMap<QString, QTreeWidgetItem*> topLevelItems;

        std::vector<ClassInfo> factory;
        getFactoryMap(factory);

        //build the registry add all component from the factory
        for (unsigned it = 0;it < factory.size();it++) {
            const QString cat = QString(factory[it].namespaceName.c_str()).trimmed();
            if (! cat.size()) continue;
            if (topLevelItems.contains(cat)) continue;

            auto item = new QTreeWidgetItem(treeView);
            item->setText(0, cat);
            item->setData(0, Qt::UserRole, skipText);
            topLevelItems[cat] = item;
        }

        for (unsigned it = 0;it < factory.size();it++) {
            const ClassInfo & classInfo = factory[it];

            QString name = QString(classInfo.className.c_str()).trimmed();
            if (!name.size()) continue;

            if (! classInfo.templateName.empty())
                name += QString("<") + QString(classInfo.templateName.c_str()) + QString(">");

            QString type = QString(classInfo.namespaceName.c_str()).trimmed();

            auto it_cat = topLevelItems.find(type);
            if (it_cat == topLevelItems.cend()) continue;

            QTreeWidgetItem* parent = *it_cat;
            auto item   = new TreeWidgetCreatorItem(classInfo.className,
                                                    classInfo.templateName,
                                                    parent);
            item->setText(0, name);
//            item->setData(0, Qt::UserRole, name);
        }

        treeView->expandAll();

        connect(treeView, &QTreeWidget::itemClicked, [&](QTreeWidgetItem *item, int)
        {
            if (TreeWidgetCreatorItem * treeItem = dynamic_cast<TreeWidgetCreatorItem*>(item)) {
                modelMenu.close();

                m_creating = true;
                m_clickPos = mapToScene(event->pos());
                m_context->do_model_createObject(treeItem->m_typeName,treeItem->m_templateName);
            }
        });

        //Setup filtering
        connect(txtBox, &QLineEdit::textChanged, [&](const QString &text) {
            for (auto& topLvlItem : topLevelItems) {
                int nb = 0;
                for (int i = 0; i < topLvlItem->childCount(); ++i) {
                    auto child = topLvlItem->child(i);

                    TreeWidgetCreatorItem * treeItem = dynamic_cast<TreeWidgetCreatorItem*>(child);
                    if (treeItem == NULL) {
                        child->setHidden(true);
                        continue;
                    }

                    QString modelName = QString(treeItem->m_typeName.c_str());
                    if (modelName.contains(text, Qt::CaseInsensitive)) {
                        child->setHidden(false);
                        nb++;
                    } else {
                        child->setHidden(true);
                    }
                }

                if (nb == 0) topLvlItem->setHidden(true);
                else topLvlItem->setHidden(false);
            }
        });

        // make sure the text box gets focus so the user doesn't have to click on it
        txtBox->setFocus();

        modelMenu.exec(event->globalPos());
    }

//    void clearScene() {
//        for (QGraphicsItem * item : scene()->items()) {
//            if (dynamic_cast<Connection *>(item)) {
//                scene()->removeItem(item);
//            }
//        }

//        for (QGraphicsItem * item : scene()->items()) {
//            if (Component * c = dynamic_cast<Component *>(item)) {
//                for (auto it=m_listener.begin();it!=m_listener.end();it++) (*it)->objectDeleted(c->getObject());

//                scene()->removeItem(item);
//            }
//        }
//    }



private:

    DataPortInfo grabPort(QPointF pos) {
        Component* cClicked = locateComponentAt(pos);
        if (! cClicked) return DataPortInfo(NULL,PORT_INVALID);
        return cClicked->getDataPortAt(pos);
    }

    Component* locateComponentAt(QPointF scenePoint) {
        QTransform viewTransform = transform();
        // items under cursor
        QList<QGraphicsItem*> items = this->scene()->items(scenePoint, Qt::IntersectsItemShape, Qt::DescendingOrder, viewTransform);

        for (auto it = items.begin();it != items.end();it++) {
            if (Component * c = dynamic_cast<Component*>(*it)) return c;
        }

        return NULL;
    }

private:
    FlowContext * m_context;
    QPointF m_clickPos;
    DataPortInfo m_grabIn;
    QPainterPath m_path;
    bool m_creating;

    std::map<ros2::flow::BaseObject*,VisualNode*> m_components;
};

}
