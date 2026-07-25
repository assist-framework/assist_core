#pragma once

#include <assist/core/model/BaseData.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/binding/AST_BaseNode.h>
#include <assist/ast/AstSaveStatus.h>

namespace assist::ast {

namespace AST_BaseDataNode {

    static bool save(core::BaseDataNode * c, AstElement * elmt) {
        AstNodeContainer * pc = elmt->as<AstNodeContainer>();
        if (!pc) return false;

        auto node = AstNodeElement::create(c->getClassName());
        node->setTemplalte(c->getTemplateName());
        node->setNamespace(c->getNamespaceName());

        auto attr = AstAttribute::create("value");
        if (save_value(c,attr) || save_proxies(c,attr) || save_connections(c,attr)) {
            node->addAttribute(attr);
            attr->bind(c);
        }

        AST_ParamsContainer::save(c,node.get());

        pc->addChild(node);

        return true;
    }

    core::BaseConnectable * getConnectableObject(core::BaseDataNode * c,const std::string & name) {
        if (core::BaseDataNode * link = dynamic_cast<core::BaseDataNode *>(c)) {
            if (name == "value") return link;
            if (name == link->getName()) return link;
        }

        return NULL;
    }


    static bool load(core::BaseDataNode * data, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr_value = pc->getAttribute("value");
        if (load_value(data,attr_value) || load_proxies(data,attr_value)) {
            attr_value->bind(data);
        }

        AST_ParamsContainer::load(data,elmt);

        for (auto attr : pc->getAttributes()) {
            if (! attr.second->getBind())
                std::cerr << "[AST] " << data->getClassName() << " has no attribute " << attr.first << " cannot load attribute in node " << data->getName() << std::endl;
        }

        return true;
    }

    static bool connect(core::BaseDataNode * data, core::BaseConnectable * c, std::stringstream  & error) {
        if (auto * node = dynamic_cast<core::BaseDataSignal*>(c)) {

            if (auto * fc = dynamic_cast<core::DataForceCast*>(c)) {
                fc->setForceCast(data->getDataTypeInfo());
                data->connect(fc);
                fc->clearForceCast();
            } else {
                data->connect(node);//->connect(&node->signal_modification);
            }

            if (data->isConnected(node)) return true;
            error << "Cannot connect data " << data->getName() << " with " << node->getName();
        } else {
            error << c->getName() << " core::BaseDataNode can only be connected to BaseDataSignal. Provided link to : " << core::helper::NameDecoder::decodeClassName(typeid(*c)) << " " << c->getName();
        }
        return false;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataNode>(&load);
        AstSaveFactory::add<core::BaseDataNode>(&save);
        AstConnectFactory::add<core::BaseDataNode>(&connect);
    }
}

}

