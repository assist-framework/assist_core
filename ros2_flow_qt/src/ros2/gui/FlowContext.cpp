#include <memory>
#include <QWidget>
#include <set>
#include <ros2/gui/FlowContext.h>
#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/qt/DataWidgetFactory.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/qt/data/InternalDataWidget.h>
#include <ros2/flow/helper/Scheduler.h>
#include <QTextStream>
#include <ros2/gui/FlowView.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <thread>
#include <ros2/flow/qt/QTScheduler.h>
#include <ros2/flow/helper/XmlLoader.h>
namespace ros2::gui {

std::map<flow::Context *, FlowContext::SPtr> s_gui_context;

FlowContext * FlowContext::getGuiContext(flow::Context * ctx) {
    auto it = s_gui_context.find(ctx);
    if (it == s_gui_context.cend()) {
        FlowContext::SPtr gui_ctx = FlowContext::SPtr(new FlowContext(ctx));
        s_gui_context[ctx] = gui_ctx;
        return gui_ctx.get();
    }

    return it->second.get();
}

FlowContext::FlowContext(flow::Context *ctx)
: m_context(ctx) {
    m_context->addListener(this);

    for (auto it=m_context->getObjects().cbegin();it!=m_context->getObjects().cend();it++) {
        notifyObjectCreated((*it).get());
    }

    ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
        std::string scene = ros2::flow::helper::FileRepository::getScenePath();
        if (scene.empty()) return;
        loadViewFile(scene.append(".view"));
    });
}

FlowContext::~FlowContext() {
    m_context->delListener(this);
}

void FlowContext::do_model_createObject(std::string cn,std::string tn,std::map<std::string,std::string> param) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        ros2::flow::BaseObjectDescription arg;
        arg.className = cn;
        arg.templateName = tn;
        arg.attributes = param;

        flow::BaseObject::SPtr obj = flow::ObjectFactory::getInstance()->createObject(&arg);
        m_context->addObject(obj);
    });
}

void FlowContext::do_model_deleteObject(flow::BaseObject * obj) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        m_context->delObject(obj);
    });
}

void FlowContext::do_model_connect(ros2::flow::BaseData * src,ros2::flow::BaseData * dst) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        src->addOutput(dst);
        dst->addInput(src);
    });
}

void FlowContext::do_model_disconnect(ros2::flow::BaseData * src,ros2::flow::BaseData * dst) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        dst->delOutput(src);
        src->delInput(dst);
    });
}

FlowObject* FlowContext::getObject(std::string name) {
    for (auto it=m_flowObjects.begin();it!=m_flowObjects.end();it++) {
        if (it->first->getName() == name ) return it->second;
    }
    return NULL;
}

//std::string FlowContext::getApplicationDirPath() {
//    return ros2::flow::helper::FileRepository::getApplicationDirPath();
//}

void FlowContext::load(std::string fileName) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        bool loaded = ros2::flow::helper::XmlLoader::loadXML(fileName,flow::Context::getRootContext());
        if (! loaded) return;
        std::string scene = ros2::flow::helper::FileRepository::getScenePath();
        if (scene.empty()) return;
        loadViewFile(scene.append(".view"));
    });
}

void FlowContext::save(std::string fileName,FlowView * view) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        bool saved = ros2::flow::helper::XmlLoader::saveXML(fileName,flow::Context::getRootContext());
        if (!saved) return;
        saveViewFile(view);
    });
}

void FlowContext::loadPlugin(std::string lib_path) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        ros2::flow::helper::PluginRepository::load_plugin(lib_path);
    });
}

void FlowContext::loadViewFile(std::string filename) {
    QFile fileView(filename.c_str());

    if (!fileView.open(QIODevice::ReadOnly)) {
        std::cout << "cannot open file " << fileView.fileName().toStdString() << std::endl;
        return;
    }

    QTextStream in(&fileView);
    while (!in.atEnd()) {
        QString line = in.readLine();

        QStringList objvalparam = line.split("=");
        if (objvalparam.size()!=2) {
            std::cerr << "Mal formated view file (split=) : " << line.toStdString() << std::endl;
            continue;
        }

        QStringList objparam = objvalparam[0].split(".");
        if (objparam.size()!=2) {
            std::cerr << "Mal formated view file (split.)" << line.toStdString() << std::endl;
            continue;
        }

        QString object = objparam[0];
        QString param = objparam[1];
        QString value = objvalparam[1];

        if (object == "__VIEW__") {
            if (param == "__rect__") {
                double N[4];
                std::istringstream is_N(value.toStdString());
                for (unsigned i=0;i<9;i++) is_N >> N[i];

                m_R = QRectF(N[0],N[1],N[2],N[3]);
            } else if (objparam[1] == "__transform__") {
                double M[9];
                std::istringstream is_M(value.toStdString());
                for (unsigned i=0;i<9;i++) is_M >> M[i];


                m_T = QTransform(M[0],M[1],M[2],M[3],M[4],M[5],M[6],M[7],M[8]);
            } else {
                std::cerr << "Mal formated view file (view.param)" << line.toStdString() << std::endl;
                continue;
            }
        } else {
            FlowObject * component = getObject(object.toStdString());
            if (component == NULL) {
                std::cerr << "Cannot find object with name " << object.toStdString() << std::endl;
                continue;
            }

            if (param == "__rect__") {
                double rect[4];
                std::istringstream is(objvalparam[1].toStdString());
                is >> rect[0];
                is >> rect[1];
                is >> rect[2];
                is >> rect[3];

                component->move(QPointF(rect[0],rect[1]));
                component->resize(rect[2],rect[3]);
            } else {
                DataStatus status;
                if (value == "export") status=EXPORTED;
                else if (value == "hide") status=HIDDEN;
                else status=VISIBLE;

                FlowData * d = component->getData(param.toStdString());
                if (d == NULL) {
                    std::cerr << "Cannot set status of data " << param.toStdString() << std::endl;
                    continue;
                }
                d->setStatus(status);
            }
        }

    }

    flow_notifySceneView(m_T,m_R);

    fileView.close();
}

void FlowContext::saveViewFile(FlowView * view) {
    ////////////////////////
    //WRITE THE VIEW FLIE //
    ////////////////////////

    std::string scenePath = flow::helper::FileRepository::getScenePath();
    QFile fileView(scenePath.append(".view").c_str());
    fileView.open(QIODevice::WriteOnly);

    QTextStream outStream(&fileView);

    for (auto it=m_flowObjects.begin();it!=m_flowObjects.end();it++) {
        FlowObject* object = it->second;

        std::stringstream ss_T;
        ss_T << object->getPos().x() << " ";
        ss_T << object->getPos().y() << " ";
        ss_T << object->width() << " ";
        ss_T << object->height() << " ";

        std::string str = object->getName() + ".__rect__=" + ss_T.str() + "\n";
        outStream << QString(str.c_str());

        for (auto it=object->getObject()->getDataFields().cbegin();it!=object->getObject()->getDataFields().cend();it++) {
            FlowData * d = object->findData(*it);

            if (d->getStatus()==HIDDEN) {
                std::string str = object->getName() + "." + d->getName() + "=hide\n";
                outStream << QString(str.c_str());
            } else if (d->getStatus()==EXPORTED) {
                std::string str = object->getName() + "." + d->getName() + "=export\n";
                outStream << QString(str.c_str());
            }
        }
    }

    m_T = view->transform();
    m_R = view->sceneRect();
    {
        double M[9] = {m_T.m11(),m_T.m12(),m_T.m13(),m_T.m21(),m_T.m22(),m_T.m23(),m_T.m31(),m_T.m32(),m_T.m33()};

        std::stringstream ss_M;
        for (unsigned i=0;i<9;i++) ss_M << M[i] << " ";

        std::string str_transform=std::string("__VIEW__.__transform__=") + ss_M.str() + "\n";
        outStream << QString(str_transform.c_str());
    }

    {
        double N[4] = {m_R.x(),m_R.y(),m_R.width(),m_R.height()};
        std::stringstream ss_N;
        for (unsigned i=0;i<4;i++) ss_N << N[i] << " ";

        std::string str_rect=std::string("__VIEW__.__rect__=") + ss_N.str() + "\n";
        outStream << QString(str_rect.c_str());
    }

    fileView.close();
}

void FlowContext::addListener(FlowMutationListener* l) {
    for (auto it=m_flowObjects.begin();it!=m_flowObjects.end();it++) {
        FlowObject * obj = it->second;
        l->objectCreated(obj);
        l->objectMoved(obj);
        l->objectResized(obj);
    }

    //create all the connections
    for (auto it=m_flowObjects.begin();it!=m_flowObjects.end();it++) {
        flow::BaseObject * obj_src = it->first;
        FlowObject * fobj_src = it->second;

        for (auto it2=obj_src->getDataFields().cbegin();it2!=obj_src->getDataFields().cend();it2++) {
            flow::BaseData * d_src = *it2;
            FlowData * fd_src = fobj_src->findData(d_src);
            if (fd_src == NULL) {
                std::cerr << "Cannot find gui data for data " << d_src->getName() << std::endl;
                continue;
            }

            for (auto it3 = d_src->getInputs().cbegin();it3!=d_src->getInputs().cend();it3++) {
                flow::BaseData * d_dst = *it3;
                flow::BaseObject * obj_dst = d_dst->getOwner();

                auto it4 = m_flowObjects.find(obj_dst);
                if (it4 == m_flowObjects.cend()) {
                    std::cerr << "Cannot find gui object for " << obj_dst->getName() << std::endl;
                    continue;
                }

                FlowObject * fobj_dst = it4->second;
                FlowData * fd_dst = fobj_dst->findData(d_dst);
                if (fd_dst == NULL) {
                    std::cerr << "Cannot find gui data for data " << d_dst->getName() << std::endl;
                    continue;
                }

                l->connectionCreated(fd_src,fd_dst);
            }
        }
    }

    l->setSceneView(m_T,m_R);

    m_listeners.insert(l);
}

void FlowContext::removeListener(FlowMutationListener* l) {
    m_listeners.erase(l);
}

void FlowContext::notifyObjectCreated(flow::BaseObject * obj) {
    ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
        auto it = m_flowObjects.find(obj);
        if (it != m_flowObjects.cend()) return;

        FlowObject * fobj = new FlowObject(obj,this);
        m_flowObjects[obj] = fobj;

        for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
            (*itl)->objectCreated(fobj);
        }
    });

}

void FlowContext::notifyObjectDeleted(flow::BaseObject *obj) {
    ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
        auto it = m_flowObjects.find(obj);
        if (it==m_flowObjects.end()) return;

        FlowObject * fobj = m_flowObjects.find(obj)->second;
        for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
            (*itl)->objectDeleted(fobj);
        }

        m_flowObjects.erase(it);
        delete fobj;
    });
}

void FlowContext::notifyDataRegistered(flow::BaseObject * obj, flow::BaseData * dst) {
    ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
        auto it = m_flowObjects.find(obj);
        if (it==m_flowObjects.end()) return;

        FlowData * fdata = it->second->registerData(dst);
        if (fdata==NULL) {
            std::cout << "notifyDataRegistered: Cannot find gui data " << std::endl;
            return;
        }

        for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
            (*itl)->dataRegistered(fdata);
        }
    });
}

void FlowContext::notifyDataUnRegistered(flow::BaseObject * obj, flow::BaseData * dst) {
    ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
        auto it = m_flowObjects.find(obj);
        if (it==m_flowObjects.end()) {
            std::cout << "notifyDataUnRegistered: cannot find gui object " << std::endl;
            return;
        }

        FlowData * fdata = it->second->findData(dst);
        if (fdata==NULL) {
            std::cout << "notifyDataUnRegistered: Cannot find gui data " << std::endl;
            return;
        }

        for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
            (*itl)->dataUnRegistered(fdata);
        }

        it->second->unRegisterData(dst);
    });
}

void FlowContext::notifyDataConnected(flow::BaseData * src, flow::BaseData * dst) {
    ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
        auto it_src = m_flowObjects.find(src->getOwner());
        if (it_src==m_flowObjects.end()) {
            std::cout << "notifyDataConnected: Cannot find gui obj_src" << std::endl;
            return;
        }
        FlowData * fsrc = it_src->second->findData(src);
        if (fsrc==NULL) {
            std::cout << "notifyDataConnected: Cannot find gui data_src" << std::endl;
            return;
        }

        auto it_dst = m_flowObjects.find(dst->getOwner());
        if (it_dst==m_flowObjects.end()) {
            std::cout << "notifyDataConnected: Cannot find gui obj_dst" << std::endl;
            return;
        }
        FlowData * fdst = it_dst->second->findData(dst);
        if (fdst==NULL) {
            std::cout << "notifyDataConnected: Cannot find gui data_dst" << std::endl;
            return;
        }

        for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
             (*itl)->connectionCreated(fsrc,fdst);
         }
    });
}

void FlowContext::notifyDataDisconnected(flow::BaseData * src, flow::BaseData * dst) {
    ros2::flow::qt::QtScheduler::qt_execute_sync([=]() {
        auto it_src = m_flowObjects.find(src->getOwner());
        if (it_src==m_flowObjects.end()) {
            std::cout << "notifyDataDisconnected: Cannot find gui obj_src " << std::endl;
            return;
        }
        FlowData * fsrc = it_src->second->findData(src);
        if (fsrc==NULL)  {
            std::cout << "notifyDataDisconnected: Cannot find gui data_src " << std::endl;
            return;
        }

        auto it_dst = m_flowObjects.find(dst->getOwner());
        if (it_dst==m_flowObjects.end()) {
            std::cout << "notifyDataDisconnected: Cannot find gui obj_dst " << std::endl;
            return;
        }
        FlowData * fdst = it_dst->second->findData(dst);
        if (fdst==NULL)  {
            std::cout << "notifyDataDisconnected: Cannot find gui data_dst " << std::endl;
            return;
        }

        for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
            (*itl)->connectionDeleted(fsrc,fdst);
        }
    });
}

void FlowContext::notifySceneChanged(std::string scene) {
    ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
         for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
             (*itl)->updateWindowTitle(scene);
         }
    });
}


////callback to viewers
void FlowContext::flow_notifyUpdateObject(FlowObject * obj) {
    ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
         for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
             (*itl)->objectUpdate(obj);
         }
    });
}

void FlowContext::flow_notifyObjectMoved(FlowObject * obj) {
    ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
         for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
             (*itl)->objectMoved(obj);
         }
    });
}

void FlowContext::flow_notifyObjectResized(FlowObject * obj) {
    ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
         for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
             (*itl)->objectResized(obj);
         }
    });
}

void FlowContext::flow_notifyDataStatusChanged(FlowData * d) {
    ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
         for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
             (*itl)->dataStatusChanged(d);
         }
    });
}

void FlowContext::flow_notifySceneView(const QTransform & T, const QRectF & R) {
    ros2::flow::qt::QtScheduler::qt_execute_async([=]() {
         for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
             (*itl)->setSceneView(T,R);
         }
    });
}

}
