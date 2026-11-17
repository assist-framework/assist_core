#pragma once

#include <assist/core/model/BaseData.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/binding/AST_BaseNode.h>
#include <assist/ast/AstSaveStatus.h>

namespace assist::ast {

namespace AST_BaseDataNode {

    static bool save(core::BaseDataNode * c, AstElement * elmt) {
        auto pc = elmt->as<AstNodeElement>();
        if (!pc) return false;

        // Unlike a TaskNode, this save handler does not delegate to
        // AST_BaseNode::save(). Keep the concrete DataNode type explicit:
        // factory availability can change between save and reload.
        const auto templateName = c->getTemplateName();
        if (!templateName.empty()) {
            auto attr = AstAttribute::create("template");
            attr->setValue(templateName);
            pc->addAttribute(attr);
            attr->bind(c);
        }

        const auto namespaceName = c->getNamespaceName();
        if (!namespaceName.empty()) {
            auto attr = AstAttribute::create("namespace");
            attr->setValue(namespaceName);
            pc->addAttribute(attr);
            attr->bind(c);
        }

        auto attr = AstAttribute::create("value");

        // A DataNode owns a local fallback and may follow one external
        // BaseDataSignal. Persist value, proxies and source connection
        // independently: all three may coexist on the same AST attribute.
        bool add = false;
        add |= save_value(c,attr);
        add |= save_proxies(c,attr);
        add |= save_connections(c,attr);

        if (add) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return AST_ParamsContainer::save(c,pc);
    }

    core::BaseConnectable * getConnectableObject(core::BaseDataNode * c,const std::string & name) {
        if (core::BaseDataNode * link = dynamic_cast<core::BaseDataNode *>(c)) {
            if (name == "value") return link;
            if (name == link->getName()) return link;
        }

        return NULL;
    }


    static bool load(core::BaseDataNode * data, AstElement * elmt) {
        auto pc = elmt->as<AstNodeElement>();
        if (!pc) return false;

        auto attr_value = pc->getAttribute("value");
        if (attr_value) {
            // These three operations are independent. A connected DataNode
            // still owns a local fallback value and may expose public proxies;
            // none of them may short-circuit restoration of its source edge.
            bool restored = false;
            restored |= load_value(data, attr_value);
            restored |= load_proxies(data, attr_value);
            restored |= load_connections(data, attr_value);
            if (restored || attr_value->hasConnection())
                attr_value->bind(data);
        }

        AST_ParamsContainer::load(data,elmt);

        // Old XML used this editor-persistence flag on plain data nodes. It
        // never changed the runtime value and has no equivalent in current TS.
        if (auto attr_save_value = pc->getAttribute("saveValue"))
            attr_save_value->bind(data);

        for (auto attr : pc->getAttributes()) {
            if (! attr.second->getBind())
                std::cerr << "[AST Load] Data node '" << data->getName() << "' ("
                          << data->getClassName() << ") has no attribute named '" << attr.first << "'." << std::endl;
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

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataNode>(&load);
        AstSaveFactory::add<core::BaseDataNode>(&save);
        AstConnectFactory::add<core::BaseDataNode>(&connect);
    
        return true;
    }();
}

}
