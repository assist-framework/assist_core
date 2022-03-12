#pragma once

#include <sofa/helper/system/FileRepository.h>
#include <filesystem>
#include <extlibs/tinyxml/tinyxml.h>
#include <sofa/type/Mat.h>
#include <fstream>
#include <sofa/core/objectmodel/Context.h>
#include <sofa/core/objectmodel/BaseData.h>
#include <sofa/core/objectmodel/Base.h>
#include <sofa/core/ObjectFactory.h>
#include <sofa/helper/system/FileRepository.h>

namespace ros2lib {

class Loader {
public:

    static bool loadFromMemory(std::string filename, sofa::core::objectmodel::BaseContext * c) {
        c->clearScene();

        TiXmlDocument doc;
        if (!doc.LoadFile(filename)) {
            std::cout << "cannot parse xml filename = " << filename << std::endl;
            return false;
        }

        TiXmlElement* rootElement =  doc.RootElement ();

        sofa::type::Mat3x3 M;
        std::istringstream is_M(rootElement->Attribute("transform"));
        is_M >> M;

        sofa::type::Vec4d N;
        std::istringstream is_N(rootElement->Attribute("rect"));
        is_N >> N;

        c->setView(M,N);

        //load plugins
        for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
            // get the name attribute of student
            if (std::string(e->Value()) == std::string("Plugin")) {
                sofa::helper::system::DataRepository.load_plugin_filename(e->Attribute("name"));
            }
        }

        //load components
        std::map<std::string,sofa::core::objectmodel::BaseData*> mapUid;
        for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
            if (std::string(e->Value()) == std::string("Component")) {
                sofa::core::objectmodel::BaseObjectDescription arg;
                arg.className = e->Attribute("type");
                arg.templateName = e->Attribute("template");

                std::map<std::string,std::string> nameToId;
                for (TiXmlElement * d = e->FirstChildElement(); d != NULL; d = d->NextSiblingElement() ) {
                    if (std::string(d->Value()) != std::string("Data")) {
                        std::cerr << "Error I should read a Data as child of component" << std::endl;
                        continue;
                    }

                    std::string name = d->Attribute("name");
                    std::string value = d->Attribute("value");
                    std::string id = d->Attribute("id");

                    arg.setAttribute(name,value);
                    nameToId[name]=id;
                }

                sofa::core::objectmodel::BaseObject::SPtr obj = sofa::core::ObjectFactory::getInstance()->createObject(&arg);
                if (obj == NULL) {
                    std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                    continue;
                }

                obj->init();
                obj->bwdInit();


                sofa::type::Vector4 rect;
                std::istringstream is(e->Attribute("rect"));
                is >> rect;

                c->addObject(obj,rect);

                for (auto it = obj->getDataFields().cbegin();it!=obj->getDataFields().cend();it++) {
                    sofa::core::objectmodel::BaseData * d = *(it);
                    std::string id = nameToId[d->getName()];
                    mapUid[id] = d;
                }
            }
        }


        //load connections
        for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
            if (std::string(e->Value()) == std::string("Connection")) {
                if (std::string(e->Attribute("in")).empty()) {
                    std::cerr << "Connection must specify input id " << std::endl;
                    continue;
                }

                if (std::string(e->Attribute("out")).empty()) {
                    std::cerr << "Connection must specify input id " << std::endl;
                    continue;
                }

                auto itIn = mapUid.find(e->Attribute("in"));
                auto itOut = mapUid.find(e->Attribute("out"));

                if (itIn == mapUid.end()) {
                    std::cerr << "Cannot find datawidget with input " << e->Attribute("in") << std::endl;
                    continue;
                }

                if (itOut == mapUid.end()) {
                    std::cerr << "Cannot find datawidget with output " << e->Attribute("out") << std::endl;
                    continue;
                }

                c->createConnection(itIn->second,itOut->second);
            }
        }

#ifdef TODO_LATER
        //load status
        for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
            if (std::string(e->Value()) == "Hide") {
                if (std::string(e->Attribute("id")).empty()) {
                    std::cerr << "You must specify the id of the data to Hide" << std::endl;
                    continue;
                }

                auto itDw = mapUid.find(e->Attribute("id"));

                if (itDw == mapUid.end()) {
                    std::cerr << "Cannot find datawidget with id " << e->Attribute("id") << std::endl;
                    continue;
                }

                itDw->second->setStatus(HIDDEN);
            } else if (std::string(e->Value()) == "Export") {
                if (std::string(e->Attribute("id")).empty()) {
                    std::cerr << "You must specify the id of the data to Export" << std::endl;
                    continue;
                }

                auto itDw = mapUid.find(e->Attribute("id"));

                if (itDw == mapUid.end()) {
                    std::cerr << "Cannot find datawidget with id " << e->Attribute("id") << std::endl;
                    continue;
                }

                itDw->second->setStatus(VISIBLE);
            }
        }
#endif
        return true;
    }


    static void saveToMemory(std::string filename, sofa::core::objectmodel::BaseContext * c) {
#ifdef TODO_LATER
        TiXmlDocument doc;
        TiXmlDeclaration * decl = new TiXmlDeclaration( "1.0", "", "" );

        TiXmlElement * root = new TiXmlElement( "Root" );


        //plugins
        for (unsigned i=0;i<sofa::helper::system::DataRepository.getLoadedPlugins().size();i++) {
            TiXmlElement * plugin = new TiXmlElement( "Plugin" );
            plugin->SetAttribute("name", sofa::helper::system::DataRepository.getLoadedPlugins()[i].c_str());
            root->LinkEndChild( plugin );
        }

        //First we export component in order to generate uid for connections
        for (unsigned i=0;i<c->getObjects().size();i++) {
            auto obj = c->getObjects()[i];

            TiXmlElement * c_xml = new TiXmlElement( "Component");
            c_xml->SetAttribute("type", obj->getClassName().c_str());
            c_xml->SetAttribute("template", obj->getTemplateName().c_str());

            type::Vec4d T(component->pos().x(),component->pos().y(),component->getWidth(),component->getHeight());
            std::stringstream ss_T;
            ss_T << T;
            c_xml->SetAttribute("rect", ss_T.str());

            for (auto it=obj->getDataFields().cbegin();it!=obj->getDataFields().cend();it++) {
                sofa::core::objectmodel::BaseData * d = *(it);

                TiXmlElement * d_xml = new TiXmlElement( "Data" );
                d_xml->SetAttribute("name", d->getName());
                d_xml->SetAttribute("value", d->getValueString());
                d_xml->SetAttribute("id", std::to_string((long)d));

                c_xml->LinkEndChild(d_xml);
            }

            root->LinkEndChild(c_xml);
        }

        for (unsigned i=0;i<c->getObjects().size();i++) {
            auto obj = c->getObjects()[i];

            for (auto it=obj->getDataFields().cbegin();it!=obj->getDataFields().cend();it++) {
                sofa::core::objectmodel::BaseData * din = *(it);

                for (auto ito=din->getOutputs().cbegin();ito!=din->getOutputs().cend();ito++) {
                    if (sofa::core::objectmodel::BaseData * dout = dynamic_cast<sofa::core::objectmodel::BaseData *>(*(ito))) {
                        TiXmlElement * l_xml = new TiXmlElement( "Connection" );
                        l_xml->SetAttribute("in",std::to_string((long)din));
                        l_xml->SetAttribute("out",std::to_string((long)dout));
                        root->LinkEndChild( l_xml );
                    }
                }
            }
        }


        //Save Status of data in the gui
        for (QGraphicsItem * item : m_view->scene()->items()) {
            if (Component * component = dynamic_cast<Component *>(item)) {
                for (unsigned i=0;i<component->getDataWidgets().size();i++) {
                    const QDataWidget * dw = component->getDataWidgets()[i];

                    if (dw->getStatus()==HIDDEN) {
                        TiXmlElement * h_xml = new TiXmlElement( "Hide" );
                        h_xml->SetAttribute("id",std::to_string((long)dw->getData()));
                        root->LinkEndChild(h_xml);
                    } else if (dw->getStatus()==VISIBLE) {
                        TiXmlElement * h_xml = new TiXmlElement( "Export" );
                        h_xml->SetAttribute("id",std::to_string((long)dw->getData()));
                        root->LinkEndChild(h_xml);
                    }

                }
            }
        }

        QTransform T = m_view->transform();
        QRectF R = m_view->sceneRect();

        type::Mat3x3 M(type::Mat3x3::Line(T.m11(),T.m12(),T.m13()),
                       type::Mat3x3::Line(T.m21(),T.m22(),T.m23()),
                       type::Mat3x3::Line(T.m31(),T.m32(),T.m33()));

        std::stringstream ss_M;
        ss_M << M;
        root->SetAttribute("transform",ss_M.str());

        type::Vec4d N(R.x(),R.y(),R.width(),R.height());
        std::stringstream ss_N;
        ss_N << N;
        root->SetAttribute("rect",ss_N.str());

        doc.LinkEndChild( decl );
        doc.LinkEndChild( root );
        doc.SaveFile( filename.c_str() );
#endif
   }


};

}
