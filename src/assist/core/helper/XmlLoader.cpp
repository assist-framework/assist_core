#include <iostream>
#include <assist/core/helper/XmlLoader.h>
#include <string>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>
#include <assist/core/helper/Scheduler.h>
#include <regex>
#include <assist/core/ObjectFactory.h>
#include <assist/core/model/ContextNode.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/type/vector.h>
#include <tinyxml.h>

namespace assist::core::helper {

static void recursive_load_from_xml(TreeElement::SPtr & root, TiXmlElement * rootElement) {
    for (const TiXmlAttribute *attr = rootElement->FirstAttribute(); attr != 0; attr = attr->Next()) {
        root->setAttribute(attr->Name(),attr->Value());
    }

    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement()) {
        TreeElement::SPtr child = TreeElement::create(e->Value());
        recursive_load_from_xml(child,e);
        root->insertEndChild(child);
    }
}

bool XmlLoader::load_document(TreeElement::SPtr & root, const std::string filename) {
    TiXmlDocument doc;
    if (!doc.LoadFile(filename)) {
        return false;
    }

    TiXmlElement * rootElement = doc.RootElement();
    root = TreeElement::create(rootElement->Value());
    recursive_load_from_xml(root,rootElement);
    return true;
}

static void recursive_save_to_xml(const TreeElement::SPtr & root, TiXmlElement * parent) {
    if (root->Value() == std::string("Connection")) return;

    TiXmlElement node(root->Value());

    for (auto it=root->attributes().cbegin();it!=root->attributes().cend();it++) {
        node.SetAttribute(it->first.c_str(),it->second.c_str());
    }

    for (auto it=root->childs().cbegin();it!=root->childs().cend();it++) {
        TreeElement::SPtr e = *it;

        recursive_save_to_xml(e,&node);
//        node.InsertEndChild(child);
    }

    parent->InsertEndChild(node);
}

template<class T>
static void save_connections_to_xml(const TreeElement::SPtr & root, T * rootXml) {
    if (root->Value() != std::string("Connection")) return;

    TiXmlElement connection("Connection");
    for (auto it=root->attributes().cbegin();it!=root->attributes().cend();it++) {
        connection.SetAttribute(it->first.c_str(),it->second.c_str());
    }

    for (unsigned i=0;i<root->childs().size();i++) {
        TiXmlElement c(root->childs()[i]->Value());

        for (auto it=root->childs()[i]->attributes().cbegin();it!=root->childs()[i]->attributes().cend();it++) {
            c.SetAttribute(it->first.c_str(),it->second.c_str());
        }

        connection.InsertEndChild(c);
    }

    rootXml->InsertEndChild(connection);
}

bool XmlLoader::save_document(TreeElement::SPtr root, const std::string filename) {
    TiXmlDocument xmlDoc;

    TiXmlDeclaration decl( "1.0", "", "" );
    xmlDoc.InsertEndChild(decl);

    TiXmlElement node(root->Value());

    for (auto it=root->childs().cbegin();it!=root->childs().cend();it++) {
        recursive_save_to_xml(*it,&node);
    }

    for (auto it=root->childs().cbegin();it!=root->childs().cend();it++) {
        save_connections_to_xml(*it,&node);
    }

    xmlDoc.InsertEndChild(node);
    return xmlDoc.SaveFile(filename);
}



}
