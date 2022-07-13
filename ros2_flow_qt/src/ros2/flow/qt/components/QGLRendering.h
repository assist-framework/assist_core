//#pragma once

//#include <QtOpenGL>
//#include <GL/glu.h>
//#include <ros2/flow/type/Vec.h>
//#include <ros2/flow/data/DataCamera.h>
//#include <ros2/flow/qt/data/InternalDataWidget.h>

//namespace ros2::gui {

//extern void initGlew();

//class QGLRendering : public QGLWidget, public ros2::flow::BaseObject {
//    Q_OBJECT
//public :
//    typedef Vec<4,double> TColor;

//    Data<flow::gl::Camera> d_camera;

//    QGLRendering(QGLFormat &f, QWidget * parent)
//    : QGLWidget(f, parent)
//    , d_camera(initData(&d_camera, "camera", "Camera")) {
//        setAutoBufferSwap(true);
//        setMinimumHeight(100);
//    }

//    void initializeGL() override {
//        initGlew();

//        glEnableClientState(GL_VERTEX_ARRAY);

//        glMatrixMode   ( GL_MODELVIEW );  // Select The Model View Matrix
//        glLoadIdentity ( );    // Reset The Model View Matrix

//        glClearColor (0,0,0,0);

//        light_ambient = TColor(0.2, 0.2, 0.2, 1.0);
//        light0_color = TColor(0.75, 0.75, 0.9, 1.0);
//        light1_color = TColor(0.4, 0.4 ,0.4 ,1.0);

//        glDepthFunc(GL_LEQUAL);
//        glClearDepth(1);
//        glEnable(GL_DEPTH_TEST);
//        //glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST);
//        glEnable(GL_LINE_SMOOTH);
//        glEnable(GL_POINT_SMOOTH);


//        GLfloat    vzero[4] = {0, 0, 0, 0};
//        GLfloat    vone[4] = {1, 1, 1, 1};

//        GLfloat    light_ambient_ptr[4] = {(GLfloat) light_ambient[0],(GLfloat)  light_ambient[1],(GLfloat)  light_ambient[2],(GLfloat) light_ambient[3]};
//        GLfloat    light0_color_ptr[4] = {(GLfloat) light0_color[0],(GLfloat)  light0_color[1],(GLfloat)  light0_color[2],(GLfloat) light0_color[3]};
//        GLfloat    light0_position_ptr[4] = {(GLfloat) light0_position[0],(GLfloat)  light0_position[1],(GLfloat)  light0_position[2],(GLfloat) 1.0};

//        GLfloat    light1_color_ptr[4] = {(GLfloat) light1_color[0],(GLfloat)  light1_color[1],(GLfloat)  light1_color[2],(GLfloat) light1_color[3]};
//        GLfloat    light1_position_ptr[4] = {(GLfloat) light1_position[0],(GLfloat)  light1_position[1],(GLfloat)  light1_position[2],(GLfloat) 1.0};

//        // Set light model
//        glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_FALSE);
//        glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_FALSE);
//        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, light_ambient_ptr);

//        // Setup 'light 0'
//        glEnable(GL_LIGHT0);
//        glLightfv(GL_LIGHT0, GL_AMBIENT, vzero);
//        glLightfv(GL_LIGHT0, GL_DIFFUSE, light0_color_ptr);
//        glLightfv(GL_LIGHT0, GL_SPECULAR, light0_color_ptr);
//        glLightfv(GL_LIGHT0, GL_POSITION, light0_position_ptr);

//        // Setup 'light 1'
//        glEnable(GL_LIGHT1);
//        glLightfv(GL_LIGHT1, GL_AMBIENT, vzero);
//        glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_color_ptr);
//        glLightfv(GL_LIGHT1, GL_SPECULAR, light1_color_ptr);
//        glLightfv(GL_LIGHT1, GL_POSITION, light1_position_ptr);

//        // Enable color tracking
//        glMaterialfv(GL_FRONT, GL_AMBIENT, vone);
//        glMaterialfv(GL_FRONT, GL_DIFFUSE, vone);
//        glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
//        glEnable(GL_COLOR_MATERIAL);
//        glShadeModel(GL_SMOOTH);

//        // disable specular
//        //glMaterialfv(GL_FRONT, GL_SPECULAR, vzero);
//        glMaterialfv(GL_FRONT, GL_SPECULAR, vone);
//        glMateriali(GL_FRONT, GL_SHININESS, 100);

//        glEnableClientState(GL_VERTEX_ARRAY);
//        //glDisableClientState(GL_NORMAL_ARRAY);
//    }

//    void resizeGL(int w, int h) {
//        glViewport(0, 0, w, h);
//        glMatrixMode   ( GL_PROJECTION );  // Select The Projection Matrix
//        glLoadIdentity ( );                // Reset The Projection Matrix
//        gluPerspective ( 40, (GLdouble)w / (GLdouble)h, 0.001*d_camera.getValue().getSimulationSize(), 100.0*d_camera.getValue().getSimulationSize());
//        glMatrixMode   ( GL_MODELVIEW );  // Select The Model View Matrix
//    }

//    void paintGL() override {
//        glClear ( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

//        GLfloat    light0_position_ptr[4] = {(GLfloat) light0_position[0],(GLfloat)  light0_position[1],(GLfloat)  light0_position[2],(GLfloat) 1.0};
//        GLfloat    light1_position_ptr[4] = {(GLfloat) light1_position[0],(GLfloat)  light1_position[1],(GLfloat)  light1_position[2],(GLfloat) 1.0};

//        glLightfv(GL_LIGHT0, GL_POSITION, light0_position_ptr);
//        glLightfv(GL_LIGHT1, GL_POSITION, light1_position_ptr);

//        computeBBox();


//        d_camera.getValue().draw(&m_visualParam);

//        for (auto it = m_visuals.begin();it != m_visuals.end();it++) {
//            (*it)->draw(&m_visualParam);
//        }

//        update();
//    }

//    void mousePressEvent(QMouseEvent *e) {
//        auto camera = d_camera.beginEdit();
//        if (e->button() == Qt::LeftButton) camera->mouseLeftPressed(e->x(),e->y());
//        else if (e->button() == Qt::RightButton) camera->mouseRightPressed(e->x(),e->y());
//        d_camera.endEdit();

//        e->accept();
//    }

//    void mouseDoubleClickEvent( QMouseEvent * e ) {
//        if (this->parentWidget()->isMaximized()) {
//            this->parentWidget()->showNormal();
//        } else {
//            this->parentWidget()->showMaximized();
//        }
//        e->accept();
//    }


//    void mouseReleaseEvent(QMouseEvent *e) {
//        d_camera.beginEdit()->mouseReleased();
//        d_camera.endEdit();

//        e->accept();
//    }

//    void wheelEvent ( QWheelEvent * e ) {
//        d_camera.beginEdit()->wheelEvent(e->delta());
//        d_camera.endEdit();

//        e->accept();
//    }

//    void mouseMoveEvent(QMouseEvent *e) {
//        d_camera.beginEdit()->mouseMoveEvent(e->x(),e->y());
//        d_camera.endEdit();

//        e->accept();
//    }

//    void computeBBox() {
//        for (auto it = m_visuals.begin();it != m_visuals.end();it++) {
//            (*it)->computeBBox(&m_bbox);
//        }
//    }

//    void resetCamera() {
//        computeBBox();

//        d_camera.beginEdit()->resetCamera(m_bbox);
//        d_camera.endEdit();

//        resizeGL(width(),height());
//    }

//    void showEvent(QShowEvent *event) {
//        resetCamera();
//        QGLWidget::showEvent(event);
//    }

//    void addVisual(ros2::flow::gl::BaseVisualModel * v) {
//        m_visuals.insert(v);
//        resetCamera();
//    }

//    void removeVisual(ros2::flow::gl::BaseVisualModel * v) {
//        m_visuals.erase(v);
//    }

//private:
//    flow::gl::VisualParams m_visualParam;

//    Vector3 light0_position;
//    Vector3 light1_position;

//    TColor light_ambient;
//    TColor light0_color;
//    TColor light1_color;

//    flow::gl::BoundingBox m_bbox;

//    std::set<ros2::flow::gl::BaseVisualModel * > m_visuals;
//};



////class VisualView : public QMainWindow, public FlowContextListener {
////    Q_OBJECT
////public :

////    VisualView()
////    : QMainWindow()
////    , m_context(ctx) {
////        QSplitter * splitter = new QSplitter(this);

////        QGLFormat glFormat(QGL::SampleBuffers);
////        glFormat.setSwapInterval(0); // vsync

////        m_tree = new TreeWidget(this);
////        m_opengl = new QGLRendering(glFormat, this);

////        splitter->addWidget(m_tree);
////        splitter->addWidget(m_opengl);

////        setCentralWidget(splitter);

////        splitter->setSizes({200, 600});

////        resize(800,600);

////        setAttribute( Qt::WA_DeleteOnClose );

////        m_context->addListener(this);
////    }

////    virtual ~VisualView() {
////        delete m_tree;
////        delete m_opengl;
////    }

////    void objectCreated(FlowObject * obj) override;

////    void objectDeleted(FlowObject * obj) override;

////    void registerData(FlowObject * obj,FlowData * d) override;

////    void unRegisterData(FlowObject * obj,FlowData * d) override;

////    void windowTitle(std::string title) override {
////        setWindowTitle(title.c_str());
////    }

////    void moveObject(FlowObject * ) override {}

////    void resizeObject(FlowObject * ) override {}

////    void dataStatusChange(FlowObject * ,FlowData * ) override {}

////    void connectionCreated(ConnectionHandler * ) override {}

////    void connectionDeleted(ConnectionHandler * ) override {}

////    void update(FlowObject * ) override {}

////    void addPlugin(std::string ) override {}

////    void setSceneView(const QTransform & , const QRectF &) override {}

////private:
////    TreeWidget * m_tree;
////    QGLRendering * m_opengl;
////    FlowContext::SPtr m_context;
////    std::map<FlowObject *, ros2::flow::gl::BaseVisualModel::SPtr> m_visuals;
////};


//}
