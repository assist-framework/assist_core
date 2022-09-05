#include <memory>
#include <set>
#include <ros2/flow/gui/FlowContext.h>
#include <ros2/flow/data/BaseData.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/BaseObject.h>
#include <ros2/flow/helper/Scheduler.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <thread>
#include <ros2/flow/helper/XmlLoader.h>
#include <ros2/flow/ObjectFactory.h>
#include <fstream>

namespace ros2::flow::gui {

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
    m_T.identity();

    m_context->addListener(this);

    for (auto it=m_context->getObjects().cbegin();it!=m_context->getObjects().cend();it++) {
        notifyObjectCreated((*it).get());
    }

    std::string scene = ros2::flow::helper::FileRepository::getScenePath();

    if (scene.empty()) return;

    loadViewFile(scene.append(".view"));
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

void FlowContext::save(std::string fileName,const Mat3x3d & R, const Vec4d & T) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        bool saved = ros2::flow::helper::XmlLoader::saveXML(fileName,flow::Context::getRootContext());
        if (!saved) return;
        saveViewFile(R,T);
    });
}

void FlowContext::loadPlugin(std::string lib_path) {
    ros2::flow::helper::Scheduler::executeAsync([=](){
        ros2::flow::helper::PluginRepository::load_plugin(lib_path);
    });
}

inline std::vector<std::string> split_string(const std::string & line, char t) {
    std::vector<std::string> res;
    std::istringstream f(line);
    std::string token;
    while (getline(f, token, t)) {
        res.push_back(token);
    }
    return res;
}

void FlowContext::loadViewFile(std::string filename) {
    std::ifstream fileView(filename);

    if (! fileView.is_open()) {
        std::cout << "cannot open file " << filename << std::endl;
        return;
    }

    std::string line;
    while ( getline (fileView,line) ) {
        std::vector<std::string> objvalparam = split_string(line,'=');
        if (objvalparam.size()!=2) {
            std::cerr << "Mal formated view file (split=) : " << line << std::endl;
            continue;
        }

        std::vector<std::string> objparam = split_string(objvalparam[0],'.');
        if (objparam.size()!=2) {
            std::cerr << "Mal formated view file (split.)" << line << std::endl;
            continue;
        }

        std::string object = objparam[0];
        std::string param = objparam[1];
        std::string value = objvalparam[1];

        if (object == "__VIEW__") {
            if (param == "__rect__") {
                double N[4];
                std::istringstream is_N(value);
                for (unsigned i=0;i<9;i++) is_N >> N[i];

                m_R = Vec4d(N[0],N[1],N[2],N[3]);
            } else if (objparam[1] == "__transform__") {
                double M[9];
                std::istringstream is_M(value);
                for (unsigned i=0;i<9;i++) is_M >> M[i];


                m_T = Mat3x3d(Mat3x3d::Line(M[0],M[1],M[2]),
                              Mat3x3d::Line(M[3],M[4],M[5]),
                              Mat3x3d::Line(M[6],M[7],M[8]));
            } else {
                std::cerr << "Mal formated view file (view.param)" << line << std::endl;
                continue;
            }
        } else {
            FlowObject * component = getObject(object);
            if (component == NULL) {
                std::cerr << "Cannot find object with name " << object << std::endl;
                continue;
            }

            if (param == "__rect__") {
                double rect[4];
                std::istringstream is(objvalparam[1]);
                is >> rect[0];
                is >> rect[1];
                is >> rect[2];
                is >> rect[3];

                component->move(Vec2d(rect[0],rect[1]));
                component->resize(rect[2],rect[3]);
            } else {
                DataStatus status;
                if (value == "export") status=EXPORTED;
                else if (value == "hide") status=HIDDEN;
                else status=VISIBLE;

                FlowData * d = component->getData(param);
                if (d == NULL) {
                    std::cerr << "Cannot set status of data " << param << std::endl;
                    continue;
                }
                d->setStatus(status);
            }
        }

    }

    fileView.close();

    flow_notifySceneView(m_T,m_R);
}

void FlowContext::saveViewFile(const Mat3x3d & R, const Vec4d & T) {
    ////////////////////////
    //WRITE THE VIEW FLIE //
    ////////////////////////

    std::string scenePath = flow::helper::FileRepository::getScenePath();
    std::ofstream outStream(scenePath.append(".view"));
    if (! outStream.is_open()) {
        std::cerr << "Cannot create file " << scenePath.append(".view") << std::endl;
        return;
    }

    for (auto it=m_flowObjects.begin();it!=m_flowObjects.end();it++) {
        FlowObject* object = it->second;

        std::stringstream ss_T;
        ss_T << object->getPos().x() << " ";
        ss_T << object->getPos().y() << " ";
        ss_T << object->width() << " ";
        ss_T << object->height() << " ";

        std::string str = object->getName() + ".__rect__=" + ss_T.str() + "\n";
        outStream << str.c_str();

        for (auto it=object->getObject()->getDataFields().cbegin();it!=object->getObject()->getDataFields().cend();it++) {
            FlowData * d = object->findData(*it);

            if (d->getStatus()==HIDDEN) {
                std::string str = object->getName() + "." + d->getName() + "=hide\n";
                outStream << str;
            } else if (d->getStatus()==EXPORTED) {
                std::string str = object->getName() + "." + d->getName() + "=export\n";
                outStream << str;
            }
        }
    }

    {
        double M[9] = {R[0][0],R[0][1],R[0][2],
                       R[1][0],R[1][1],R[1][2],
                       R[2][0],R[2][1],R[2][2]};

        std::stringstream ss_M;
        for (unsigned i=0;i<9;i++) ss_M << M[i] << " ";

        std::string str_transform=std::string("__VIEW__.__transform__=") + ss_M.str() + "\n";
        outStream << str_transform;
    }

    {
        double N[4] = {T[0],T[1],T[2],T[3]};

        std::stringstream ss_N;
        for (unsigned i=0;i<4;i++) ss_N << N[i] << " ";

        std::string str_rect=std::string("__VIEW__.__rect__=") + ss_N.str() + "\n";
        outStream << str_rect;
    }

    outStream.close();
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
    auto it = m_flowObjects.find(obj);
    if (it != m_flowObjects.cend()) return;

    FlowObject * fobj = new FlowObject(obj,this);
    m_flowObjects[obj] = fobj;

    for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
        (*itl)->objectCreated(fobj);
    }
}

void FlowContext::notifyObjectDeleted(flow::BaseObject *obj) {
    auto it = m_flowObjects.find(obj);
    if (it==m_flowObjects.end()) return;

    FlowObject * fobj = m_flowObjects.find(obj)->second;
    for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
        (*itl)->objectDeleted(fobj);
    }

    m_flowObjects.erase(it);
    delete fobj;
}

void FlowContext::notifyDataRegistered(flow::BaseObject * obj, flow::BaseData * dst) {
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
}

void FlowContext::notifyDataUnRegistered(flow::BaseObject * obj, flow::BaseData * dst) {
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
}

void FlowContext::notifyDataConnected(flow::BaseData * src, flow::BaseData * dst) {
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
}

void FlowContext::notifyDataDisconnected(flow::BaseData * src, flow::BaseData * dst) {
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
}

void FlowContext::notifySceneChanged(std::string scene) {
     for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
         (*itl)->updateWindowTitle(scene);
     }
}


////callback to viewers
void FlowContext::flow_notifyUpdateObject(FlowObject * obj) {
     for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
         (*itl)->objectUpdate(obj);
     }
}

void FlowContext::flow_notifyObjectMoved(FlowObject * obj) {
     for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
         (*itl)->objectMoved(obj);
     }
}

void FlowContext::flow_notifyObjectResized(FlowObject * obj) {
     for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
         (*itl)->objectResized(obj);
     }
}

void FlowContext::flow_notifyDataStatusChanged(FlowData * d) {
     for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
         (*itl)->dataStatusChanged(d);
     }
}

void FlowContext::flow_notifySceneView(const Mat3x3d & T, const Vec4d & R) {
     for (auto itl=m_listeners.cbegin();itl!=m_listeners.cend();itl++) {
         (*itl)->setSceneView(T,R);
     }
}

}
