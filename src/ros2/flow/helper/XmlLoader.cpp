#include <iostream>
#include <ros2/flow/helper/XmlLoader.h>
#include <tinyxml.h>
#include <string>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <regex>
#include <ros2/flow/ObjectFactory.h>

namespace ros2::flow::helper {


inline BaseNode * getObjectFromName(std::string name,const std::vector<BaseNode *> & ctx) {
    for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return NULL;
}


bool XmlLoader::loadXML(const std::string & filename,Context * ctx) {
#if 0
    TiXmlDocument doc;
    if (!doc.LoadFile(filename)) {
        std::cout << "cannot parse xml filename = " << filename << std::endl;
        return false;
    }

    ros2::flow::helper::FileRepository::setScenePath(filename);

    TiXmlElement * rootElement = doc.RootElement ();

    ctx->clear();

    //load plugins
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        // get the name attribute of student
        if (std::string(e->Value()) == std::string("RequiredPlugin")) {
            if(e->Attribute("plugin")==NULL) continue;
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

        flow::BaseObject * obj = flow::ObjectFactory::getInstance()->createObject(ctx, &arg);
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

        auto object = ctx->findObject(objdata[0]);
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

    for (auto it=ctx->getObjects().cbegin();it!=ctx->getObjects().cend();it++) {
        (*it)->init();
    }
#endif
    return true;
}


bool XmlLoader::saveXML(const std::string & filename, const Context *ctx) {
    std::cout << "SAVE " << filename << std::endl;

    FileRepository::setScenePath(filename);

#if 0
    TiXmlDocument xmlDoc;

    TiXmlElement node("Node");

    auto objects = ctx->getObjects();

    //plugins
    std::set<std::string> plugins;
    ros2::flow::helper::PluginRepository::getLoadedPlugins(plugins);

    for (auto it=plugins.cbegin();it!=plugins.cend();it++) {
        TiXmlElement plugin("RequiredPlugin");
        plugin.SetAttribute("plugin",it->c_str());
        node.InsertEndChild(plugin);
    }

    //First we export component in order to generate uid for connections
    for (auto it=objects.cbegin();it!=objects.cend();it++) {
        BaseObject * object = *it;
        TiXmlElement component(object->getClassName());

        if (! object->getTemplateName().empty())
            component.SetAttribute("template", object->getTemplateName().c_str());

        for (auto itd=object->getDataFields().cbegin();itd!=object->getDataFields().cend();itd++) {
            BaseData * d = (*itd);

            if (d->isLinked())
                component.SetAttribute(d->getName(), d->getLinkPath());
            else {
                if (! d->isModified()) continue;
                if (d->hasOption(DataOption::NO_SAVE)) continue;
                component.SetAttribute(d->getName(), d->getValueString());
            }
        }

        node.InsertEndChild(component);
    }

    ros2::flow::helper::FileRepository::setScenePath(filename);

    TiXmlDeclaration decl( "1.0", "", "" );
    xmlDoc.InsertEndChild(decl);
    xmlDoc.InsertEndChild(node);
    xmlDoc.SaveFile(filename);

    ros2::flow::helper::FileRepository::setScenePath(filename);
#endif
    return true;
}

}
