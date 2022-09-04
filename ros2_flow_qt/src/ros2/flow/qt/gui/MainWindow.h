#pragma once

#include <QMenuBar>
#include <QMainWindow>
#include <QApplication>
#include <filesystem>
#include <QDockWidget>
#include <QXmlStreamReader>
#include <QXmlStreamWriter>
#include <QTextStream>
#include <ros2/flow/qt/gui/FlowView.h>
#include <ros2/flow/gui/FlowContext.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <ros2/flow/qt/QTScheduler.h>
#include <ros2/flow/helper/FileRepository.h>

namespace ros2::flow::qt::gui {

class MainWindow : public QMainWindow, public ros2::flow::gui::FlowMutationListener {
    Q_OBJECT
public:
    typedef std::shared_ptr<MainWindow> SPtr;
    typedef ros2::flow::gui::FlowObject FlowObject;
    typedef ros2::flow::gui::FlowData FlowData;
    typedef ros2::flow::gui::FlowContext FlowContext;

private:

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

public:

    static MainWindow::SPtr create(FlowContext * fc, bool closeOnQuit) {
        MainWindow * mw;

        ros2::flow::qt::QtScheduler::qt_execute_sync([&mw,&fc,&closeOnQuit]() {
            mw = new MainWindow(fc);
            mw->showNormal();

            if (closeOnQuit) {
                QObject::connect(mw, &QWidget::destroyed, [=]() {
                    ros2::flow::helper::Scheduler::stop();
                } );
            }
        });

        return SPtr(mw);
    }

    virtual ~MainWindow () {
        m_context->removeListener(this);
        delete m_view;
    }

    void objectMoved(FlowObject * obj) override {
        ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
            m_view->objectMoved(obj);
        });
    }

    void objectResized(FlowObject * obj) override {
        ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
            m_view->objectResized(obj);
        });
    }

    void dataStatusChanged(FlowData * d) override {
        ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
            m_view->dataStatusChanged(d);
        });
    }

    void dataRegistered(FlowData * d) override {
        ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
            m_view->dataRegistered(d);
        });
    }

    void dataUnRegistered(FlowData * d) override {
        ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
            m_view->dataUnRegistered(d);
        });
    }

    void objectUpdate(FlowObject * obj) override {
        ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
            m_view->objectUpdate(obj);
        });
    }

    void objectCreated(FlowObject * obj) override {
        ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
            m_view->objectCreated(obj);
        });
    }

    void objectDeleted(FlowObject * obj) override {
        ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
            m_view->objectDeleted(obj);
        });
    }

    void connectionCreated(FlowData * src,FlowData * dst) override {
        ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
            m_view->connectionCreated(src,dst);
        });
    }

    void connectionDeleted(FlowData * src,FlowData * dst) override {
        ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
            m_view->connectionDeleted(src,dst);
        });
    }

    void updateWindowTitle(std::string title) override {
        ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
            setWindowTitle(title.c_str());
        });
    }

    void setSceneView(const Mat3x3d & T, const Vec4d & R) override {
        ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
            QTransform t_qt(T[0][0],T[0][1],T[0][2],
                            T[1][0],T[1][1],T[1][2],
                            T[2][0],T[2][1],T[2][2]);

            QRect r_qt(R[0],R[1],R[2],R[3]);

            m_view->setSceneView(t_qt,r_qt);
        });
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

            QTransform m_T = m_view->transform();
            QRectF m_R = m_view->sceneRect();

            Mat3x3d R(Mat3x3d::Line(m_T.m11(),m_T.m12(),m_T.m13()),
                      Mat3x3d::Line(m_T.m21(),m_T.m22(),m_T.m23()),
                      Mat3x3d::Line(m_T.m31(),m_T.m32(),m_T.m33()));

            Vec4d T(m_R.x(),m_R.y(),m_R.width(),m_R.height());

            m_context->save(fn_ext.toStdString(),R,T);
        }
    }



private:

    FlowView * m_view;
    FlowContext * m_context;
};

}
