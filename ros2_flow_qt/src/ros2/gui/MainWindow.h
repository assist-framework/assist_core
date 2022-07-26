#pragma once

#include <QMenuBar>
#include <QMainWindow>
#include <QApplication>
#include <filesystem>
#include <QDockWidget>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QTextStream>
#include <ros2/gui/FlowView.h>
#include <ros2/gui/FlowContext.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <ros2/flow/qt/QTScheduler.h>
#include <ros2/flow/helper/FileRepository.h>

namespace ros2::gui {

class MainWindow : public QMainWindow, public FlowMutationListener {
    Q_OBJECT
public:

    MainWindow(FlowContext * ctx)
    : QMainWindow()
    , m_context(ctx) {
        m_view = new FlowView(ctx, this);

        QAction * saveAction = new QAction(QStringLiteral("Save"), this);
        saveAction->setShortcut(QKeySequence(tr("Ctrl+s", "Save")));
        connect(saveAction, &QAction::triggered, this, &MainWindow::save);
        addAction(saveAction);

        QAction * loadAction = new QAction(QStringLiteral("Load"), this);
        loadAction->setShortcut(QKeySequence(tr("Ctrl+l", "Load")));
        connect(loadAction, &QAction::triggered, this, &MainWindow::load);
        addAction(loadAction);

        QMenu * pluginMenu = new QMenu(QStringLiteral("Plugin"), this);

        connect(pluginMenu, &QMenu::aboutToShow, [=]() {
            pluginMenu->clear();

            QAction * loadPlugin = new QAction(QStringLiteral("Load Plugin"), pluginMenu);
            connect(loadPlugin, &QAction::triggered, this, &MainWindow::load_plugin);
            pluginMenu->addAction(loadPlugin);

            std::set<std::string> plugins;
            ros2::flow::helper::PluginRepository::getLoadedPlugins(plugins);

            for (auto it=plugins.cbegin();it!=plugins.cend();it++) {
                QAction * plugin = new QAction((*it).c_str(), pluginMenu);
                pluginMenu->addAction(plugin);
            }
        });



//        QAction * openglAction = new QAction(QStringLiteral("OpenGL"), this);
//        connect(openglAction, &QAction::triggered, [=]() {
//            ros2::gui::VisualView * vv = new ros2::gui::VisualView(m_context);
//            vv->showNormal();
//        });
//        addAction(openglAction);

        QMenu * options = new QMenu(QStringLiteral("Options"), this);

        QAction * sceenshot = new QAction(QStringLiteral("Screenshot"), options);
        sceenshot->setShortcut(QKeySequence(tr("Ctrl+p", "Screenshot")));
        connect(sceenshot, &QAction::triggered, std::bind(&MainWindow::take_screenshot,this));
        addAction(sceenshot);

        QAction * center = new QAction(QStringLiteral("Center View"), options);
        sceenshot->setShortcut(QKeySequence(tr("Ctrl+v", "Center View")));
        connect(center, &QAction::triggered, [=]() {
            m_view->scale(1,1);
            m_view->fitInView(m_view->scene()->itemsBoundingRect());
            m_view->setSceneRect(m_view->scene()->itemsBoundingRect());
        });


        options->addAction(center);
        options->addAction(sceenshot);


        menuBar()->addAction(saveAction);
        menuBar()->addAction(loadAction);
        menuBar()->addMenu(pluginMenu);
//        menuBar()->addAction(openglAction);

        menuBar()->addMenu(options);

        setCentralWidget(m_view);

//        m_visual = new VisualView(this, m_context);

        this->resize(800,600);

        setAttribute( Qt::WA_DeleteOnClose );

        m_context->addListener(this);
    }

    virtual ~MainWindow () {
        m_context->removeListener(this);
        delete m_view;
    }

    void objectMoved(FlowObject * obj) override {
        m_view->objectMoved(obj);
    }

    void objectResized(FlowObject * obj) override {
        m_view->objectResized(obj);
    }

    void dataStatusChanged(FlowData * d) override {
        m_view->dataStatusChanged(d);
    }

    void dataRegistered(FlowData * d) override {
        m_view->dataRegistered(d);
    }

    void dataUnRegistered(FlowData * d) override {
        m_view->dataUnRegistered(d);
    }

    void objectUpdate(FlowObject * obj) override {
        m_view->objectUpdate(obj);
    }

    void objectCreated(FlowObject * obj) override {
        m_view->objectCreated(obj);
    }

    void objectDeleted(FlowObject * obj) override {
        m_view->objectDeleted(obj);
    }

    void connectionCreated(FlowData * src,FlowData * dst) override {
        m_view->connectionCreated(src,dst);
    }

    void connectionDeleted(FlowData * src,FlowData * dst) override {
        m_view->connectionDeleted(src,dst);
    }

    void updateWindowTitle(std::string title) override {
        setWindowTitle(title.c_str());
    }

    void setSceneView(const QTransform & T, const QRectF & R) override {
        m_view->setSceneView(T,R);
    }

    void take_screenshot() {
        QTransform T = m_view->transform();
        QRectF R = m_view->sceneRect();

        m_view->scale(1,1);
        m_view->fitInView(m_view->scene()->itemsBoundingRect());
        m_view->setSceneRect(m_view->scene()->itemsBoundingRect());

        QSize size = m_view->scene()->itemsBoundingRect().size().toSize()*4;
        QImage img(size, QImage::Format_ARGB32_Premultiplied);
        QPainter painter(&img);
        m_view->render(&painter);
        QPixmap pix;
        pix.convertFromImage(img);

//        QPixmap pix = m_view->grab();

        m_view->setSceneView(T,R);

        QString fileName = QFileDialog::getSaveFileName(nullptr,
                                         "Save Scene",
                                         QDir::currentPath(),
                                         "Png Files (*.png)");
        pix.save(fileName);
    }

    void load_plugin() {
        QString startDir = ((flow::helper::PluginRepository::getPluginDirPath()+"/../plugins").c_str());

        QString fileName = QFileDialog::getOpenFileName(NULL,
                                         "Open Plugin",
                                         startDir,
                                         "Plugin Files (*.so)",
                                         0,
                                         QFileDialog::DontUseNativeDialog);

        if (fileName.size()) {
            QFileInfo fileInfo(fileName);
            QString fileInfoName = fileInfo.baseName();

//            if (fileInfoName.contains(QString("_gl"))) {
//                fileInfoName = fileInfoName.left(fileInfoName.lastIndexOf('_'));
//            } else if (fileInfoName.contains(QString("_qt"))) {
//                fileInfoName = fileInfoName.left(fileInfoName.lastIndexOf('_'));
//            }

            QString lib = fileInfoName.left(fileInfoName.lastIndexOf('.'));

            m_context->loadPlugin(lib.toStdString());
        }
    }


    void load() {
        std::string scenePath = flow::helper::FileRepository::getScenePath();
        QString startDir = (scenePath.empty()) ? QDir::homePath() : scenePath.c_str();

        QString fileName = QFileDialog::getOpenFileName(nullptr,
                                         "Open Scene",
                                         startDir,
                                         "Flow Files (*.flow)",
                                         0,
                                         QFileDialog::DontUseNativeDialog);

        if (fileName.size()) {
            m_context->load(fileName.toStdString());
        }
    }

    void save() {
        std::string scenePath = flow::helper::FileRepository::getScenePath();
        QString startDir = (scenePath.empty()) ? QDir::homePath() : scenePath.c_str();

        QString fileName = QFileDialog::getSaveFileName(nullptr,
                                         tr("Open Flow Scene"),
                                         startDir,
                                         tr("Flow Files (*.flow)"),
                                         0,
                                         QFileDialog::DontUseNativeDialog);

        if (fileName.size()) {
            QFileInfo fileInfo(fileName);
            QString fn_ext = fileInfo.path() + "/" + fileInfo.baseName() + ".flow";
            m_context->save(fn_ext.toStdString(),m_view);
        }
    }



private:

    FlowView * m_view;
    FlowContext * m_context;
};

}
