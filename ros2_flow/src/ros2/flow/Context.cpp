#include <ros2/flow/Context.h>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <tinyxml.h>
#include <regex>

namespace ros2::flow {

static Context * s_root = NULL;

Context * Context::getRootContext() {
    return s_root;
}

void Context::setRootContext(Context *c) {
    s_root = c;
}

bool Context::loadXML(const std::string & filename,ros2::flow::Context::SPtr & ctx) {
    TiXmlDocument doc;
    if (!doc.LoadFile(filename)) {
        std::cout << "cannot parse xml filename = " << filename << std::endl;
        return false;
    }

    ctx->clear();

    ros2::flow::helper::FileRepository::setScenePath(filename);

    TiXmlElement * rootElement = doc.RootElement ();

    //load plugins
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        // get the name attribute of student
        if (std::string(e->Value()) == std::string("RequiredPlugin")) {
            ros2::flow::helper::PluginRepository::load_plugin(e->Attribute("plugin"));
        }

    }

    std::map<ros2::flow::BaseData *,std::string> linkToCreate;
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;

        ros2::flow::BaseObjectDescription arg;
        arg.className = e->Value();
        if (e->Attribute("template")) arg.templateName = e->Attribute("template");

        std::map<std::string,std::string> datatolink; //dataname->linkpath
        for (const TiXmlAttribute * attr = e->FirstAttribute(); attr!=0; attr = attr->Next()) {
            if (std::string(attr->Name()) == "template") continue;

            if (attr->Value()[0] == '@') {
                datatolink[attr->Name()] = std::string(attr->Value()+1);
            } else {
                arg.setAttribute(attr->Name(),attr->Value());
            }
        }

//        for (auto it=datatolink.cbegin();it!=datatolink.cend();it++) {
//            std::cout << it->first << "->" << it->second << std::endl;
//        }

        auto obj = ctx->createObject(&arg);
        if (obj == NULL) {
            std::cerr << "Error cannot create object with type " << arg.className << std::endl;
            continue;
        }

        for (auto it=datatolink.cbegin();it != datatolink.cend(); it++) {
            std::string dataName = it->first;
            std::string link = it->second;

            // we create the link later since object may not be already created
            ros2::flow::BaseData * d = obj->findData(dataName);
            if (d == NULL) {
                std::cerr << "Cannot find data " << dataName << " to link in " << obj->getName() << std::endl;
            } else {
                linkToCreate[d] = link;
            }
        }
    }

    for (auto it=linkToCreate.begin();it!=linkToCreate.end();it++) {
        std::string link = it->second;
        std::regex regex("\\.");
        std::vector<std::string> objdata(std::sregex_token_iterator(link.begin(), link.end(), regex, -1),std::sregex_token_iterator());

        if (objdata.size() != 2) {
            std::cerr << "mal formated link " << link << std::endl;
            continue;
        }

        auto object = ctx->getObject(objdata[0]);
        if (object == NULL) {
            std::cerr << "Destination object in link does not exists " << objdata[0] << std::endl;
            continue;
        }

        ros2::flow::BaseData * dsrc = object->findData(objdata[1].c_str());
        if (dsrc == NULL) {
            std::cerr << "Object " << objdata[0] << " does not have data named " << objdata[1] << std::endl;
            continue;
        }

        ros2::flow::BaseData * ddst = it->first;

        dsrc->addOutput(ddst);
    }

    return true;
}


bool Context::saveXML(const std::string & filename,ros2::flow::Context::SPtr & ctx) {
    TiXmlDocument xmlDoc;
    //    QFile fileScene(filename.c_str());
//    if (! fileScene.open(QIODevice::WriteOnly)) {
//        std::cerr << "Cannot open file" << filename << std::endl;
//        return false;
//    }

//    QFileInfo info(fileScene);
////        setScenePath(info.absoluteFilePath().toStdString());

//    QXmlStreamWriter xmlWriter(&fileScene);
//    xmlWriter.setAutoFormatting(true);
//    xmlWriter.writeStartDocument();

//    xmlWriter.writeStartElement("Node");
    TiXmlElement node("Node");

    //plugins
    std::vector<std::string> plugins;
    ros2::flow::helper::PluginRepository::getLoadedPlugins(plugins);

    for (auto it=plugins.cbegin();it!=plugins.cend();it++) {
        TiXmlElement plugin("RequiredPlugin");
        plugin.SetAttribute("plugin",it->c_str());
        node.InsertEndChild(plugin);
    }

    //First we export component in order to generate uid for connections
    for (auto it=ctx->m_objects.cbegin();it!=ctx->m_objects.cend();it++) {
        BaseObject * object = (*it).get();
        TiXmlElement component(object->getClassName());

        if (! object->getTemplateName().empty())
            component.SetAttribute("template", object->getTemplateName().c_str());

        for (auto itd=object->getDataFields().cbegin();itd!=object->getDataFields().cend();itd++) {
            BaseData * d = (*itd);
            if (! d->isModified()) continue;
//            if (! d->needSave()) continue;

            if (d->isLinked())
                component.SetAttribute(d->getName(), d->getLinkPath());
            else
                component.SetAttribute(d->getName(), d->getValueString());
        }

        node.InsertEndChild(component);
    }

    xmlDoc.InsertEndChild(node);
    xmlDoc.SaveFile(filename);

    return true;
}

}
